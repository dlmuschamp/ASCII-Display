/**
 * @file screen.h
 * @brief screen manager that stores screen "pixels" as a char* on the heap and
 * information about the screen dimensions.
 *
 * Provides the screen struct, functions to create/destroy the screen object on
 * the heap, fill screen rows, columns, specific position 2D positions, and
 * create screen borders with a given character.
 *
 */
#ifndef screen_H
#define screen_H

#include <stddef.h>
#include <sys/ioctl.h>

typedef struct {
        size_t screen_rows;
        size_t screen_cols;
        size_t total_cells;
        size_t expected_bytes;
        char *screen_cells;
        size_t iov_count; // Going to be of length: (2 * screen.row) + 2
        struct iovec *iov;
} screen;

/**
 * @brief Allocates a screen struct on the heap. 0-Indexed. Stores the entire
 * screen as a 1D char*.
 *
 * @param ws current terminal dimensions
 * @return pointer to screen object
 */
screen *screen_create(const struct winsize *ws);

/**
 * @brief Frees the screen objects allocated memory
 *
 * @param s must not be null
 */
void screen_destroy(screen *s);

/**
 * @brief Fills in each cell within the given row with the provided character c.
 *
 * @param s NOT NULL
 * @param row within bounds of the screen
 * @param c ascii characters
 */
void screen_fill_row(screen *s, size_t r, const char c);

/**
 * @brief Fills in each cell within the given column with the provided character
 * c.
 *
 * @param s NOT NULL
 * @param col within bounds of the screen
 * @param c ascii characters
 */
void screen_fill_col(screen *s, size_t col, const char c);

/**
 * @brief Converts a 2D array index [row][col] into a 1D array index when
 * interacting with the screen's cells.
 *
 * @param s NOT NULL
 * @param r within screen bounds
 * @param c within screen bounds
 * @return 1D index equivalent
 */
static inline size_t screen_idx_1D(screen *s, size_t r, size_t c) {
        return (r * s->screen_cols) + c;
}

/**
 * @brief Fills the value of the screen at position [row][col] with the provided
 * character c.
 *
 * @param s NOT NULL
 * @param row within screen
 * @param col within screen
 * @param c ascii character
 */
void screen_fill_position(screen *s, size_t row, size_t col, const char c);

/**
 * @brief Fills in the border of the screen with the provided character.
 *
 * @param s NOT NULL
 * @param r within bounds of the screen
 * @param c ascii characters
 */
void screen_create_border(screen *s, const char c);

/**
 * @brief Prints out the screen cells. NOT FOR FINAL IMPLEMENTATION JUST FOR
 * TESTING
 *
 * @param s NOT NULL
 */
void screen_print_cells(screen *s);

/**
 * @brief Renders the current screen by writing a header, each row, and a footer
 * to STDOUT.
 *
 * @param s NOT NULL
 * @return 0 on success, -1 on failure
 */
int screen_render(screen *s);
#endif //! screen_H
