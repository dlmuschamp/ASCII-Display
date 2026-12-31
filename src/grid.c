#include "grid.h"
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <unistd.h>

// Grid Headers and footers
static char *header = "\x1b[?2026h\x1b[H";
static char *footer = "\x1b[?2026l";
static char *nl = "\n";

/**
 * @brief helper that initializes the iovec struct within the grid object
 *
 * @param g NOT NULL
 * @return 0 on success, -1 on failure
 */
static int iovec_init(Grid *g) {
        // using assert to catch mistakes during programming, not necessarily
        // different decisions during normal control flow
        assert(g != NULL);
        assert(g->grid_cells != NULL);
        assert(g->grid_rows > 0 && g->grid_cols > 0);

        errno = 0;
        long iov_max = sysconf(_SC_IOV_MAX);

        g->iov_count = (2 * g->grid_rows) + 2;
        if ((iov_max == -1 && errno != 0) ||
            (iov_max > 0 && g->iov_count > (size_t)iov_max) ||
            g->iov_count > (size_t)INT_MAX) {
                perror("sysconf(_SC_IOV_MAX)");
                goto err_iov_count_invalid;
        }

        g->iov = malloc(g->iov_count * sizeof(*g->iov));
        if (!g->iov) {
                perror("malloc on iovec");
                goto err_iov_malloc_failed;
        }

        // do header first, loop till one before last, then add footer
        // header, row0, \n, row1, \n, row2, ....
        g->iov[0].iov_base = header;
        g->iov[0].iov_len = strlen(header);
        g->iov[g->iov_count - 1].iov_base = footer;
        g->iov[g->iov_count - 1].iov_len = strlen(footer);

        for (size_t r = 0; r < g->grid_rows; r++) {
                g->iov[2 * r + 1].iov_base = &g->grid_cells[r * g->grid_cols];
                g->iov[2 * r + 1].iov_len = g->grid_cols;
                g->iov[2 * r + 2].iov_base = nl;
                g->iov[2 * r + 2].iov_len = 1;
        }

        return 0;

err_iov_malloc_failed:
err_iov_count_invalid:
        g->iov = NULL;
        g->iov_count = 0;
        return -1;
}

static void iovec_destroy(Grid *g) {
        assert(g != NULL);
        free(g->iov);
        g->iov = NULL;
        g->iov_count = 0;
        return;
}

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

        // Assign all associated values
        g->grid_rows = (size_t)ws->ws_row;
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
        int iovec_status = iovec_init(g);

        if (iovec_status == -1) {
                grid_destroy(g);
                return NULL;
        }

        return g;
}

void grid_destroy(Grid *g) {
        if (!g) {
                return;
        }

        iovec_destroy(g);
        free(g->grid_cells);
        free(g);
        return;
}

void grid_fill_row(Grid *g, size_t row, const char c) {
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

void grid_fill_col(Grid *g, size_t col, const char c) {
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

void grid_fill_position(Grid *g, size_t row, size_t col, const char c) {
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

void grid_create_border(Grid *g, const char c) {
        if (!g || !g->grid_cells) {
                fprintf(stderr, "Grid or grid_cells is null.\n");
                return;
        }

        grid_fill_row(g, 0, c);
        grid_fill_row(g, g->grid_rows - 1, c);
        grid_fill_col(g, 0, c);
        grid_fill_col(g, g->grid_cols - 1, c);
}

void grid_print_cells(Grid *g) {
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

int grid_render(Grid *g) {
        if (!g || !g->iov) {
                return -1;
        }

        ssize_t bytes_written =
            writev(STDOUT_FILENO, g->iov, (int)g->iov_count);
        if (bytes_written == -1) {
                perror("writev");
                return -1;
        }

        return 0;
}
