#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "grid.h"

int main (void) {
    // figure out dimensions of the terminal 
    if (!isatty(STDOUT_FILENO)) {
        perror("isatty");
        return EXIT_FAILURE;

    }

    struct winsize ws = {0};
    if(ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1) {
        perror("TIOCGWINSZ");
        return EXIT_FAILURE;
    }


    //fprintf(stdout, "Rows: %hu \t Columns: %hu\n", ws.ws_row, ws.ws_col);
    // reserve one contiguous block of memory on the heap to serve as my grid 
    // fill in my grid
    // push out the entire buffer at once by writing to stdout and flushing 
    
    Grid *g = grid_create(&ws);
    if (!g) {
        return EXIT_FAILURE;
    }

    createBorder(g, '-');
    fillPos(g, g->grid_rows / 2, g->grid_cols / 2, 'x');
    printGridCells(g);


    grid_destroy(g);
    return EXIT_SUCCESS;
}

