#define _POSIX_C_SOURCE 200809L
#include "frame_io.h"
#include "grid.h"
#include <bits/time.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define ROW_BUFFER 2  // Ensure we have room for our header and footer
#define TARGET_FPS 30 // Make sure to update frame.c fps argument
#define NS_PER_SEC 1000000000L

int main(int argc, char *argv[]) {
        int exit_code = EXIT_FAILURE;
        Grid *g = NULL;
        Frame *f = NULL;
        FILE *ffmpeg_stream = NULL;
        bool term_mode_on = false;

        if (argc < 2) {
                fprintf(stderr,
                        "Incorrect number of arguments passed. Expected at "
                        "least 2. argc: %d\n",
                        argc);
                return EXIT_FAILURE;
        }

        if (!isatty(STDOUT_FILENO)) {
                perror("isatty");
                return EXIT_FAILURE;
        }

        struct winsize ws = {0};
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
                perror("TIOCGWINSZ");
                return EXIT_FAILURE;
        }

        if (ws.ws_row <= ROW_BUFFER) {
                fprintf(stderr, "Insufficient terminal height. Rows: %hu\n",
                        ws.ws_row);
                return EXIT_FAILURE;
        }
        ws.ws_row -= ROW_BUFFER;

        g = grid_create(&ws);
        if (!g) {
                goto cleanup;
        }

        const char *mediaFilePath = argv[1];

        f = frame_create(&ws);
        if (!f) {
                goto cleanup;
        }

        ffmpeg_stream = frame_stream_open(f, mediaFilePath);
        if (!ffmpeg_stream) {
                goto cleanup;
        }

        static const char term_enter[] = "\x1b[?1049h\x1b[?25l\x1b[2J";
        if (write(STDOUT_FILENO, term_enter, (sizeof(term_enter) - 1)) == -1) {
                perror("write");
                goto cleanup;
        }

        exit_code = EXIT_SUCCESS;
        struct timespec deadline = {0};
        if (clock_gettime(CLOCK_MONOTONIC, &deadline) == -1) {
                perror("clock_gettime");
                goto cleanup;
        }

        int stream_status = -1;
        while ((stream_status = frame_stream_read(f, ffmpeg_stream)) == 1) {
                if (frame_map_to_grid(f, g) == -1 || grid_render(g)) {
                        goto cleanup;
                }

                deadline.tv_nsec += NS_PER_SEC / TARGET_FPS;
                while (deadline.tv_nsec >= NS_PER_SEC) {
                        deadline.tv_nsec -= NS_PER_SEC;
                        deadline.tv_sec++;
                }

                int sleep_rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME,
                                               &deadline, NULL);

                if (sleep_rc != 0 && sleep_rc != EINTR) {
                        fprintf(stderr, "clock_nanosleep failed: %d\n",
                                sleep_rc);
                        goto cleanup;
                }
        }

        if (stream_status == 0) {
                int close_status = frame_stream_close(ffmpeg_stream);
                ffmpeg_stream = NULL;
                if (close_status == 0) {
                        exit_code = EXIT_SUCCESS;
                }
        }

cleanup:
        if (term_mode_on) {
                static const char term_exit[] = "\x1b[?25h\x1b[?1049l";
                write(STDOUT_FILENO, term_exit, (sizeof(term_exit) - 1));
        }

        if (ffmpeg_stream) {
                if (frame_stream_close(ffmpeg_stream) == -1) {
                        exit_code = EXIT_FAILURE;
                }
        }

        frame_destroy(f);
        grid_destroy(g);
        return exit_code;
}
