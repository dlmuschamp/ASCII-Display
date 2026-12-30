/**
 * @file grid.h
 * @brief Grid manager that stores grid "pixels" as a char* on the heap and
 * information about the grid dimensions.
 *
 * Provides the Grid struct, functions to create/destroy the grid object on the
 * heap, fill grid rows, columns, specific position 2D positions, and create
 * grid borders with a given character.
 *
 */
#ifndef GRID_H
#define GRID_H

#include <stddef.h>
#include <sys/ioctl.h>

typedef struct {
        size_t grid_rows;
        size_t grid_cols;
        size_t expected_bytes;
        size_t total_cells;
        // use iovec to handle the \n and keep the rest of this implementatoin
        // clean
        char *grid_cells;
} Grid;

/**
 * @brief Allocates a grid struct on the heap. 0-Indexed. Stores the entire grid
 * as a 1D char*.
 *
 * @param ws current terminal dimensions
 * @return pointer to grid object
 */
Grid *grid_create(const struct winsize *ws);

/**
 * @brief Frees the grid objects allocated memory
 *
 * @param g must not be null
 */
void grid_destroy(Grid *g);

/**
 * @brief Fills in each cell within the given row with the provided character c.
 *
 * @param g not null
 * @param row within bounds of the grid
 * @param c ascii characters
 */
void fillRow(Grid *g, size_t r, const char c);

/**
 * @brief Fills in each cell within the given column with the provided character
 * c.
 *
 * @param g not null
 * @param col within bounds of the grid
 * @param c ascii characters
 */
void fillCol(Grid *g, size_t col, const char c);

/**
 * @brief Converts a 2D array index [row][col] into a 1D array index when
 * interacting with the grid's cells.
 *
 * @param g not null
 * @param r within grid bounds
 * @param c within grid bounds
 * @return 1D index equivalent
 */
static inline size_t grid_idx_1D(Grid *g, size_t r, size_t c) {
        return (r * g->grid_cols) + c;
}

/**
 * @brief Fills the value of the grid at position [row][col] with the provided
 * character c.
 *
 * @param g not null
 * @param row within grid
 * @param col within grid
 * @param c ascii character
 */
void fillPos(Grid *g, size_t row, size_t col, const char c);

/**
 * @brief Fills in the border of the grid with the provided character.
 *
 * @param g not null
 * @param r within bounds of the grid
 * @param c ascii characters
 */
void createBorder(Grid *g, const char c);

/**
 * @brief Prints out the grid cells. NOT FOR FINAL IMPLEMENTATION JUST FOR
 * TESTING
 *
 * @param g not null
 */
void printGridCells(Grid *g);

#endif //! GRID_H
