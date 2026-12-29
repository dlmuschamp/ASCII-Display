#include "source.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char lowContrastRamp[] = " .:-=+*#%@";
static const size_t lowContrastLen = sizeof(lowContrastRamp) - 1;

static const char highContrastRamp[] = " .'`^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
static const size_t highContrastLen = sizeof(highContrastRamp) - 1;

int readRawFrame(Grid* g, const char* path)
{
    if (!g || !g->grid_cells) {
        fprintf(stderr, "Grid or grid_cells is null.\n");
        return -1;
    }

    if (!path) {
        fprintf(stderr, "Path is null.\n");
        return -1;
    }

    FILE* fp = fopen(path, "rb");
    if (!fp) {
        perror("fopen");
        return -1;
    }

    uint8_t* pixels = malloc(g->total_cells * sizeof(uint8_t));
    if (!pixels) {
        perror("malloc on pixels");
        fclose(fp);
        return -1;
    }

    size_t bytes_read = fread(pixels, sizeof(*pixels), g->total_cells, fp);
    // reading in less bytes than the pixels is not a direct failure. input binary
    // stream might be smaller than the pixels
    if (bytes_read != g->total_cells) {
        if (ferror(fp) != 0) {
            perror("fread");
        }

        if (feof(fp) != 0) {
            fprintf(stderr, "Short frame; Bytes Read: %zu, Expected :%zu\n", bytes_read, g->total_cells);
        }

        free(pixels);
        fclose(fp);
        return -1;
    }
    // not using fillPos because then id have to convert this into a 2D positoin
    // but since I have access to g->grid_cells directly, im just going to index
    // it directly
    for (size_t i = 0; i < bytes_read; i++) {
        uint8_t brightnessIdx = (size_t)pixels[i] * lowContrastLen / 256;
        g->grid_cells[i] = lowContrastRamp[brightnessIdx];
    }

    fclose(fp);
    free(pixels);
    return 0;
}
