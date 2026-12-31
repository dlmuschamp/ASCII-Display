#include "frame_io.h"
#include "grid.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define ROW_BUFFER 2 // Ensure we have room for our header and footer

int main(int argc, char *argv[]) {
        // figure out dimensions of the terminal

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
        ws.ws_row -= ROW_BUFFER;

        Grid *g = grid_create(&ws);
        if (!g) {
                return EXIT_FAILURE;
        }

        const char *mediaFilePath = argv[1];

        Frame *f = frame_create(&ws);
        if (!f) {
                grid_destroy(g);
                return EXIT_FAILURE;
        }

        if (frame_read(f, mediaFilePath) != 0 || frame_map_to_grid(f, g) != 0) {
                frame_destroy(f);
                grid_destroy(g);
                return EXIT_FAILURE;
        }

        frame_destroy(f);
        grid_render(g);
        grid_destroy(g);
        return EXIT_SUCCESS;
}
