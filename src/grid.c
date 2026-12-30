#include "grid.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROW_OFFSET 2 // account for the top and bottom

Grid *grid_create(const struct winsize *ws) {
        if (!ws) {
                fprintf(stderr, "Winsize is nullptr.\n");
                return NULL;
        }

        if (ws->ws_row == 0 || ws->ws_col == 0) {
                fprintf(stderr,
                        "Winsize contains invalid dimensions (row or col has "
                        "dimension 0). Unable to create grid.\n");
                return NULL;
        }

        Grid *g = malloc(sizeof(Grid));
        if (!g) {
                perror("malloc on grid object");
                return NULL;
        }

        g->grid_rows = (size_t)ws->ws_row - ROW_OFFSET;
        g->grid_cols = (size_t)ws->ws_col;
        g->total_cells = g->grid_rows * g->grid_cols;
        g->expected_bytes = g->total_cells * sizeof(char);

        g->grid_cells = malloc(g->expected_bytes);
        if (!g->grid_cells) {
                perror("malloc on grid cells");
                free(g);
                return NULL;
        }

        memset(g->grid_cells, ' ', g->total_cells);

        return g;
}

void grid_destroy(Grid *g) {
        if (!g) {
                return;
        }

        free(g->grid_cells);
        free(g);
}

void fillRow(Grid *g, size_t row, const char c) {
        if (!g || !g->grid_cells) {
                fprintf(stderr, "Grid or grid_cells is null.\n");
                return;
        }

        if (row >= g->grid_rows) {
                fprintf(stderr,
                        "Provided row outside of grid bounds. Row: %zu\n", row);
                return;
        }

        memset(&g->grid_cells[row * g->grid_cols], c, g->grid_cols);
}

void fillCol(Grid *g, size_t col, const char c) {
        if (!g || !g->grid_cells) {
                fprintf(stderr, "Grid or grid_cells is null.\n");
                return;
        }

        if (col >= g->grid_cols) {
                fprintf(
                    stderr,
                    "Provided column outside of grid bounds. Columns: %zu\n",
                    col);
                return;
        }

        for (size_t i = col; i < g->total_cells; i += g->grid_cols) {
                g->grid_cells[i] = c;
        }
}

void fillPos(Grid *g, size_t row, size_t col, const char c) {
        if (!g || !g->grid_cells) {
                fprintf(stderr, "Grid or grid_cells is null.\n");
                return;
        }

        if (row >= g->grid_rows || col >= g->grid_cols) {
                fprintf(stderr,
                        "Provided an invalid row or cell index. Row: %zu \t "
                        "Column: %zu\n",
                        row, col);
                return;
        }

        g->grid_cells[grid_idx_1D(g, row, col)] = c;
}

void createBorder(Grid *g, const char c) {
        if (!g || !g->grid_cells) {
                fprintf(stderr, "Grid or grid_cells is null.\n");
                return;
        }

        fillRow(g, 0, c);
        fillRow(g, g->grid_rows - 1, c);
        fillCol(g, 0, c);
        fillCol(g, g->grid_cols - 1, c);
}

void printGridCells(Grid *g) {
        if (!g || !g->grid_cells) {
                fprintf(stderr, "Grid or grid_cells is null.\n");
                return;
        }

        for (size_t i = 0; i < g->total_cells; i++) {
                fprintf(stdout, "%c", g->grid_cells[i]);

                if ((i + 1) % g->grid_cols == 0) {
                        fprintf(stdout, "\n");
                }
        }
}
