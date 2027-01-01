#include "screen.h"
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/uio.h>
#include <unistd.h>

// screen Headers and footers
static char *header = "\x1b[?2026h\x1b[H";
static char *footer = "\x1b[?2026l";
static char *nl = "\n";

/**
 * @brief helper that initializes the iovec struct within the screen object
 *
 * @param s NOT NULL
 * @return 0 on success, -1 on failure
 */
static int iovec_init(screen *s) {
        // using assert to catch mistakes during programming, not necessarily
        // different decisions during normal control flow
        assert(s != NULL);
        assert(s->screen_cells != NULL);
        assert(s->screen_rows > 0 && s->screen_cols > 0);

        errno = 0;
        long iov_max = sysconf(_SC_IOV_MAX);

        s->iov_count = (2 * s->screen_rows) + 2;
        if ((iov_max == -1 && errno != 0) ||
            (iov_max > 0 && s->iov_count > (size_t)iov_max) ||
            s->iov_count > (size_t)INT_MAX) {
                perror("sysconf(_SC_IOV_MAX)");
                goto err_iov_count_invalid;
        }

        s->iov = malloc(s->iov_count * sizeof(*s->iov));
        if (!s->iov) {
                perror("malloc on iovec");
                goto err_iov_malloc_failed;
        }

        // do header first, loop till one before last, then add footer
        // header, row0, \n, row1, \n, row2, ....
        s->iov[0].iov_base = header;
        s->iov[0].iov_len = strlen(header);
        s->iov[s->iov_count - 1].iov_base = footer;
        s->iov[s->iov_count - 1].iov_len = strlen(footer);

        for (size_t r = 0; r < s->screen_rows; r++) {
                s->iov[2 * r + 1].iov_base =
                    &s->screen_cells[r * s->screen_cols];
                s->iov[2 * r + 1].iov_len = s->screen_cols;
                s->iov[2 * r + 2].iov_base = nl;
                s->iov[2 * r + 2].iov_len = 1;
        }

        return 0;

err_iov_malloc_failed:
err_iov_count_invalid:
        s->iov = NULL;
        s->iov_count = 0;
        return -1;
}

static void iovec_destroy(screen *s) {
        assert(s != NULL);
        free(s->iov);
        s->iov = NULL;
        s->iov_count = 0;
        return;
}

screen *screen_create(const struct winsize *ws) {
        if (!ws) {
                fprintf(stderr, "Winsize is nullptr.\n");
                return NULL;
        }

        if (ws->ws_row == 0 || ws->ws_col == 0) {
                fprintf(stderr,
                        "Winsize contains invalid dimensions (row or col has "
                        "dimension 0). Unable to create screen.\n");
                return NULL;
        }

        screen *s = malloc(sizeof(screen));
        if (!s) {
                perror("malloc on screen object");
                return NULL;
        }

        // Assign all associated values
        s->screen_rows = (size_t)ws->ws_row;
        s->screen_cols = (size_t)ws->ws_col;
        s->total_cells = s->screen_rows * s->screen_cols;
        s->expected_bytes = s->total_cells * sizeof(char);
        s->screen_cells = malloc(s->expected_bytes);

        if (!s->screen_cells) {
                perror("malloc on screen cells");
                free(s);
                return NULL;
        }

        memset(s->screen_cells, ' ', s->total_cells);
        int iovec_status = iovec_init(s);

        if (iovec_status == -1) {
                screen_destroy(s);
                return NULL;
        }

        return s;
}

void screen_destroy(screen *s) {
        if (!s) {
                return;
        }

        iovec_destroy(s);
        free(s->screen_cells);
        free(s);
        return;
}

void screen_fill_row(screen *s, size_t row, const char c) {
        if (!s || !s->screen_cells) {
                fprintf(stderr, "screen or screen_cells is null.\n");
                return;
        }

        if (row >= s->screen_rows) {
                fprintf(stderr,
                        "Provided row outside of screen bounds. Row: %zu\n",
                        row);
                return;
        }

        memset(&s->screen_cells[row * s->screen_cols], c, s->screen_cols);
}

void screen_fill_col(screen *s, size_t col, const char c) {
        if (!s || !s->screen_cells) {
                fprintf(stderr, "screen or screen_cells is null.\n");
                return;
        }

        if (col >= s->screen_cols) {
                fprintf(
                    stderr,
                    "Provided column outside of screen bounds. Columns: %zu\n",
                    col);
                return;
        }

        for (size_t i = col; i < s->total_cells; i += s->screen_cols) {
                s->screen_cells[i] = c;
        }
}

void screen_fill_position(screen *s, size_t row, size_t col, const char c) {
        if (!s || !s->screen_cells) {
                fprintf(stderr, "screen or screen_cells is null.\n");
                return;
        }

        if (row >= s->screen_rows || col >= s->screen_cols) {
                fprintf(stderr,
                        "Provided an invalid row or cell index. Row: %zu \t "
                        "Column: %zu\n",
                        row, col);
                return;
        }

        s->screen_cells[screen_idx_1D(s, row, col)] = c;
}

void screen_create_border(screen *s, const char c) {
        if (!s || !s->screen_cells) {
                fprintf(stderr, "screen or screen_cells is null.\n");
                return;
        }

        screen_fill_row(s, 0, c);
        screen_fill_row(s, s->screen_rows - 1, c);
        screen_fill_col(s, 0, c);
        screen_fill_col(s, s->screen_cols - 1, c);
}

void screen_print_cells(screen *s) {
        if (!s || !s->screen_cells) {
                fprintf(stderr, "screen or screen_cells is null.\n");
                return;
        }

        for (size_t i = 0; i < s->total_cells; i++) {
                fprintf(stdout, "%c", s->screen_cells[i]);

                if ((i + 1) % s->screen_cols == 0) {
                        fprintf(stdout, "\n");
                }
        }
}

int screen_render(screen *s) {
        if (!s || !s->iov) {
                return -1;
        }

        ssize_t bytes_written =
            writev(STDOUT_FILENO, s->iov, (int)s->iov_count);
        if (bytes_written == -1) {
                perror("writev");
                return -1;
        }

        return 0;
}
