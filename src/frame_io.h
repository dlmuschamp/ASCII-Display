/**
 * @file frame_io.h
 * @brief Frame manager that recieves input from a file path and outputs into a
 * provided grid.
 *
 * Provides functions to read bytes into a grid and setup ffmpeg to format
 * inputs.
 */

#ifndef FRAME_IO_H
#define FRAME_IO_H

#include "grid.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/ioctl.h>

typedef struct {
        size_t channels; // default to 1 for grayscale
        size_t width;
        size_t height;
        size_t expected_bytes;
        size_t total_pixels;
        uint8_t *pixel_buffer;
} Frame;

// originally read frame but going to have that as a separate functoin for
// create
// TODO: refactor so frame_map_to_grid instead reads the data from the current
// frame into the char * grid buffer
/**
 * @brief loads a binary frame into the grid cells by assigning the values in
 * the grid as unsigned 8-bit integers.
 *
 * @param g not null
 * @return 0 on success, -1 on failure
 */
int frame_map_to_grid(const Frame *f, Grid *g);

// TODO: Implement channel selection
/**
 * @brief allocates an empty frame object containing channel, terminal
 * dimensions, and expected number of bytes to later be read.
 *
 * @return pointer to frame object
 */
Frame *frame_create(const struct winsize *ws);

/**
 * @brief frees the memory associated with the current frame
 *
 * @param f not null
 */
void frame_destroy(Frame *f);

/**
 * @brief given a filepath, read the raw binary data into the frame pixel buffer
 * using ffmpeg
 *
 * @param f not null
 * @param path filepath to an mp4 (for now will add other toggles maybe)
 * @return 0 on success, -1 on failure
 */
int frame_read(Frame *f, const char *path);

#endif // !FRAME_IO_H
