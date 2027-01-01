#include "frame_io.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char lowContrastRamp[] = " .:-=+*#%@";
static const size_t lowContrastLen = sizeof(lowContrastRamp) - 1;

static const char highContrastRamp[] =
    " .'`^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
static const size_t highContrastLen = sizeof(highContrastRamp) - 1;

#define FFMPEG_CMD                                                             \
        "ffmpeg -hide_banner -loglevel error -nostdin -i '%s' "                \
        "-an -sn "                                                             \
        "-vf "                                                                 \
        "\"format=gray,fps=30,scale='max(1,min(%zu,trunc(%zu*dar*2)))':'max("  \
        "1,min(%"                                                              \
        "zu,"                                                                  \
        "trunc(%zu/(dar*2))))':flags=area,pad=%zu:%zu:(ow-iw)/2:(oh-ih)/"      \
        "2:black\" -f "                                                        \
        "rawvideo -"

int frame_map_to_screen(const Frame *f, screen *s) {
        if (!s || !s->screen_cells || !f || !f->pixel_buffer) {
                fprintf(stderr, "screen, screen cells, or path is null.\n");
                return -1;
        }

        if (f->width != s->screen_cols || f->height != s->screen_rows) {
                fprintf(stderr, "Frame and screen dimensions do not match.\n");
                return -1;
        }

        if (f->channels != 1) {
                fprintf(stderr,
                        "Only 1-channel grayscale is supported right now.\n");
                return -1;
        }

        for (size_t i = 0; i < f->total_pixels; i++) {
                size_t brightnessIdx =
                    (size_t)f->pixel_buffer[i] * highContrastLen / 256;
                s->screen_cells[i] = highContrastRamp[brightnessIdx];
        }

        return 0;
}

// TODO: Implement channel selection
Frame *frame_create(const struct winsize *ws) {
        if (!ws) {
                fprintf(stderr, "Winsize is null.\n");
                return NULL;
        }

        if (ws->ws_col == 0 || ws->ws_row == 0) {
                fprintf(stderr, "Invalid terminal dimensions. Either row or "
                                "col has dimension of 0 or is too small.\n");
                return NULL;
        }

        Frame *f = malloc(sizeof(Frame));
        if (!f) {
                perror("malloc on frame");
                return NULL;
        }

        f->channels = 1; // will have this for now but change in the future
        f->width = ws->ws_col;
        f->height = ws->ws_row;
        f->total_pixels = f->width * f->height;
        f->expected_bytes = f->total_pixels * f->channels * sizeof(uint8_t);

        f->pixel_buffer = malloc(f->expected_bytes);
        if (!f->pixel_buffer) {
                perror("malloc on frame pixel buffer");
                free(f);
                return NULL;
        }

        return f;
}

void frame_destroy(Frame *f) {
        if (!f) {
                return;
        }

        free(f->pixel_buffer);
        free(f);
}

int frame_read(Frame *f, const char *path) {
        if (!f || !f->pixel_buffer || !path) {
                fprintf(stderr,
                        "Either Frame, pixel buffer, or path is null.\n");
                return -1;
        }

        // create the ffmpeg command

        // assume failure by default when writing goto
        int ret = -1;
        FILE *ffmpeg_stream = NULL;
        char cmd[1024]; // arbritary length

        int written =
            snprintf(cmd, sizeof(cmd), FFMPEG_CMD, path, f->width, f->height,
                     f->height, f->width, f->width, f->height);

        if (written < 0 || (size_t)written >= sizeof(cmd)) {
                fprintf(stderr, "Failed to build ffmpeg command.\n");
                goto cleanup;
        }

        ffmpeg_stream = popen(cmd, "r");
        if (!ffmpeg_stream) {
                perror("opening ffmpeg stream");
                goto cleanup;
        }

        size_t ffmpeg_bytes_read =
            fread(f->pixel_buffer, sizeof(*f->pixel_buffer), f->expected_bytes,
                  ffmpeg_stream);

        if (ffmpeg_bytes_read < f->expected_bytes) {
                if (ferror(ffmpeg_stream) != 0) {
                        perror("reading ffmpeg bytes into frame buffer");
                } else if (feof(ffmpeg_stream) != 0) {
                        fprintf(stderr,
                                "Short frame; Bytes Read: %zu, Expected :%zu\n",
                                ffmpeg_bytes_read, f->expected_bytes);
                }
                goto cleanup;
        }

        ret = 0;

cleanup:
        if (ffmpeg_stream) {
                int status = pclose(ffmpeg_stream);
                if (status == -1) {
                        perror("closing ffmpeg stream");
                        ret = -1;
                } else if (WIFEXITED(status)) {
                        int exit_code = WEXITSTATUS(status);
                        if (exit_code != 0) {
                                fprintf(stderr, "ffmpeg exited with code %d\n",
                                        exit_code);
                                ret = -1;
                        }
                } else {
                        fprintf(stderr, "ffmpeg exited unexpectedly\n");
                        ret = -1;
                }
        }

        return ret;
}

FILE *frame_stream_open(const Frame *f, const char *path) {
        if (!f || !path) {
                fprintf(stderr, "Either Frame or path is null.\n");
                return NULL;
        }

        FILE *ffmpeg_stream = NULL;
        char cmd[1024]; // arbritary length

        // create the ffmpeg command
        int written =
            snprintf(cmd, sizeof(cmd), FFMPEG_CMD, path, f->width, f->height,
                     f->height, f->width, f->width, f->height);

        if (written < 0 || (size_t)written >= sizeof(cmd)) {
                fprintf(stderr, "Failed to build ffmpeg command.\n");
                return NULL;
        }

        ffmpeg_stream = popen(cmd, "r");
        if (!ffmpeg_stream) {
                perror("opening ffmpeg stream");
                return NULL;
        }

        return ffmpeg_stream;
}

// return 1 on full frame, 0 on clean EOF, -1 on error or truncated
int frame_stream_read(Frame *f, FILE *ffmpeg_stream) {
        if (!f || !f->pixel_buffer || !ffmpeg_stream) {
                fprintf(
                    stderr,
                    "Either Frame, pixel buffer, or ffmpeg stream is null.\n");
                return -1;
        }

        size_t ffmpeg_bytes_read =
            fread(f->pixel_buffer, 1, f->expected_bytes, ffmpeg_stream);

        if (ffmpeg_bytes_read == f->expected_bytes) {
                return 1;
        } else if (ffmpeg_bytes_read == 0 && feof(ffmpeg_stream) != 0) {
                return 0;
        } else if (ferror(ffmpeg_stream)) {
                perror("fread");
                return -1;
        } else {
                fprintf(stderr, "Short frame: read %zu bytes, expected %zu.\n",
                        ffmpeg_bytes_read, f->expected_bytes);
                return -1;
        }
}

int frame_stream_close(FILE *ffmpeg_stream) {
        if (!ffmpeg_stream) {
                return 0;
        }

        int status = pclose(ffmpeg_stream);
        if (status == -1) {
                perror("pclose");
                return -1;
        }

        if (WIFEXITED(status)) {
                int code = WEXITSTATUS(status);
                if (code == 0) {
                        return 0;
                }

                fprintf(stderr, "ffmpeg exited with code: %d\n", code);
        } else if (WIFSIGNALED(status)) {

                fprintf(stderr, "ffmpeg killed by signal code: %d\n",
                        WTERMSIG(status));
        } else {
                fprintf(stderr, "ffmpeg ended abnormally with status: %d\n",
                        status);
        }

        return -1;
}
