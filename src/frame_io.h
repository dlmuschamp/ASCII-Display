/**
 * @file frame_io.h
 * @brief Frame manager that recieves input from a file path and outputs into a
 * provided screen.
 *
 * Provides functions to read bytes into a screen and setup ffmpeg to format
 * inputs.
 */

#ifndef FRAME_IO_H
#define FRAME_IO_H

#include "screen.h"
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
// TODO: refactor so frame_map_to_screen instead reads the data from the current
// frame into the char * screen buffer
/**
 * @brief loads a binary frame into the screen cells by assigning the values in
 * the screen as unsigned 8-bit integers.
 *
 * @param s NOT NULL
 * @return 0 on success, -1 on failure
 */
int frame_map_to_screen(const Frame *f, screen *s);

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
 * @param f NOT NULL
 */
void frame_destroy(Frame *f);

/**
 * @brief given a filepath, read the raw binary data into the frame pixel buffer
 * using ffmpeg
 *
 * @param f NOT NULL
 * @param path filepath to an mp4 (for now will add other toggles maybe)
 * @return 0 on success, -1 on failure
 */
int frame_read(Frame *f, const char *path);

/**
 * @brief generates a ffmpeg query containing the current frame dimensions, and
 * opens a stream using that query
 *
 * @param f NOT NULL
 * @param path NOT NULL
 * @return stream on success, NULL on failure
 */
FILE *frame_stream_open(const Frame *f, const char *path);

/**
 * @brief reads the ffmpeg stream into the frame's pixel buffer
 *
 * @param ffmpeg_stream NOT NULL
 * @param stream NOT NULL
 * @return 1 on full frame, 0 on clean EOF, -1 on error or truncated
 */
int frame_stream_read(Frame *f, FILE *ffmpeg_stream_stream);

/**
 * @brief closes the ffmpeg stream
 *
 * @param ffmpeg_stream NOT NULL
 * @return 0 on success, -1 on failure
 */
int frame_stream_close(FILE *ffmpeg_stream);

#endif // !FRAME_IO_H
