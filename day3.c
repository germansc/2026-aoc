/*
 * Advent of Code 2026 - Day 3: Foggy Forest
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>


/* A flat map with one newline padding byte between rows. */
struct grid {
    char *data;
    ssize_t width, height, stride;
};

static inline char *grid_at(const struct grid *g, ptrdiff_t x, ptrdiff_t y)
{
    return &g->data[(y * g->stride) + x];
}

/* Read all of stdin into a flat grid; the buffer includes the newline chars. */
static struct grid grid_read(FILE *f)
{
    size_t len = 0;
    size_t cap = 4096;
    size_t n;

    char *buf = malloc(cap);
    if (!buf)
        DIE("out of memory");

    while ((n = fread(buf + len, 1, cap - len, f)) > 0) {
        len += n;
        if (len == cap) {
            char *tmp;
            tmp = realloc(buf, cap *= 2);
            if (!tmp)
                DIE("out of memory");
            buf = tmp;
        }
    }
    buf[len] = '\0';

    ssize_t width = (ssize_t)strcspn(buf, "\n");
    ssize_t height = 0;
    ssize_t stride = width + 1;
    char *p;

    for (p = buf; *p; p++) {
        if (*p == '\n') {
            height++;
        }
    }

    if (len > 0 && buf[len - 1] != '\n') {
        height++;
    }

    return (struct grid){buf, width, height, stride};
}


/* Print the map dimensions and contents. */
__attribute__((unused)) // used for debug
static void grid_print(struct grid *grid)
{
    if (grid->data != NULL) {
        printf("GRID: (%zdx%zd)\n", grid->width, grid->height);
        printf("%s", grid->data);
    }
}


/* Count tree-squares considering the one at (x,y) the top-left (top-most for rotated ones) corner. */
static void count_squares(const struct grid *g, ssize_t x, ssize_t y, int *aligned, int *rotated)
{
    ssize_t max_ox = MIN(g->width - x, g->height - y) - 1;
    ssize_t ox, oy;

    *aligned = 0;
    *rotated = 0;

    for (ox = 1; ox <= max_ox; ox++) {
        ssize_t max_oy = MIN(x, g->height - 1 - y - ox);

        /* Squares with oy = 0 are grid-aligned for part 1. */
        for (oy = 0; oy <= max_oy; oy++) {
            int b = *grid_at(g, x + ox, y + oy) == '#';
            int c = *grid_at(g, x + (ox - oy), y + (ox + oy)) == '#';
            int d = *grid_at(g, x - oy, y + ox) == '#';

            if (b && c && d) {
                DEBUG_LOG("square corner=(%zd,%zd) ox=%zd oy=%zd\n", x, y, ox, oy);

                if (oy == 0)
                    (*aligned)++;
                else
                    (*rotated)++;
            }
        }
    }
}


/* Squares found in each orientation. */
struct counts {
    int aligned;
    int rotated;
};


/* Scan every tree and sum the squares it anchors. */
static struct counts solve(struct grid *g)
{
    ssize_t x, y;
    struct counts total = {0};

    for (y = 0; y < g->height; y++) {
        for (x = 0; x < g->width; x++) {
            if (*grid_at(g, x, y) != '#') {
                continue;
            }

            int aligned = 0;
            int rotated = 0;

            count_squares(g, x, y, &aligned, &rotated);

            total.aligned += aligned;
            total.rotated += rotated;
        }
    }

    return total;
}


int main(void)
{
    struct grid grid = grid_read(stdin);

    struct counts counts = solve(&grid);

    DEBUG_LOG("Aligned: %d\n", counts.aligned);
    DEBUG_LOG("Rotated: %d\n", counts.rotated);

    printf("Part 1: %d\n", counts.aligned);
    printf("Part 2: %d\n", counts.aligned + counts.rotated);

    free(grid.data);
    return EXIT_SUCCESS;
}
