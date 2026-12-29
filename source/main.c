#include "grid.h"
#include "source.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>

int main(int argc, char* argv[])
{
    // figure out dimensions of the terminal

    if (argc != 2) {
        fprintf(stderr,
            "Incorrect number of arguments passed. Expected 2. argc: %d\n",
            argc);
        return EXIT_FAILURE;
    }

    if (!isatty(STDOUT_FILENO)) {
        perror("isatty");
        return EXIT_FAILURE;
    }

    struct winsize ws = { 0 };
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
        perror("TIOCGWINSZ");
        return EXIT_FAILURE;
    }

    Grid* g = grid_create(&ws);
    if (!g) {
        return EXIT_FAILURE;
    }

    const char* rawFramePath = argv[1];
    if (readRawFrame(g, rawFramePath)) {
        grid_destroy(g);
        return EXIT_FAILURE;
    }

    printGridCells(g);

    grid_destroy(g);
    return EXIT_SUCCESS;
}
