#ifndef SOURCE_H
#define SOURCE_H

#include "grid.h"
#include <errno.h>
#include <stdio.h>

/**
 * @brief loads a binary frame into the grid cells by reading the values in as
 * unsigned 8-bit integers.
 *
 * @param g not null
 * $ return -1 on failure, 0 on success.
 */
int readRawFrame(Grid *g, const char *path);

#endif // !SOURCE_H
