/*
 * Advent of Code 2026 - Day 3: Foggy Forest
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>


struct grid {
    char *data;
    ssize_t width, height, stride;
};

static inline int grid_in(const struct grid *g, ptrdiff_t x, ptrdiff_t y)
{
    return x >= 0 && x < g->width && y >= 0 && y < g->height;
}

static inline char *grid_at(const struct grid *g, ptrdiff_t x, ptrdiff_t y)
{
    return &g->data[(y * g->stride) + x];
}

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


__attribute__((unused)) static void grid_print(struct grid *grid)
{
    if (grid->data != NULL) {
        printf("GRID: (%zdx%zd)\n", grid->width, grid->height);
        printf("%s", grid->data);
    }
}

/* Checks if the given grid @g contains a tree square from top-left corner (@x,@y)
 * with sides of size @offset */
static int check_square(struct grid *g, ssize_t x, ssize_t y, ssize_t offset)
{
    if (!grid_in(g, x + offset, y + offset))
        return 0;

    char b = *grid_at(g, x + offset, y);
    char c = *grid_at(g, x, y + offset);
    char d = *grid_at(g, x + offset, y + offset);

    return b == c && c == d;
}


/* Finds all rotated tree-squares considering the (x,y) pair as the top-most corner. */
static int check_rotated_squares(const struct grid *g, ssize_t x, ssize_t y)
{
    int count = 0;
    ssize_t max_ox = MIN(g->width - x, g->height - y) - 1;
    ssize_t ox, oy;

    for (ox = 1; ox <= max_ox; ox++) {
        ssize_t max_oy = MIN(x, g->height - 1 - y - ox);

        for (oy = 1; oy <= max_oy; oy++) {
            int b = *grid_at(g, x + ox, y + oy) == '#';
            int c = *grid_at(g, x + (ox - oy), y + (ox + oy)) == '#';
            int d = *grid_at(g, x - oy, y + ox) == '#';

            if (b && c && d) {
                DEBUG_LOG("rotated square corner=(%zd,%zd) ox=%zd oy=%zd\n", x, y, ox, oy);
                count++;
            }
        }
    }

    return count;
}


/* Results structure */
struct counts {
    int aligned;
    int rotated;
};


static struct counts solve(struct grid *g)
{
    int aligned = 0;
    int rotated = 0;
    ssize_t x, y, offset;

    for (y = 0; y < g->height; y++) {
        for (x = 0; x < g->width; x++) {
            if (*grid_at(g, x, y) != '#') {
                continue;
            }

            rotated += check_rotated_squares(g, x, y);

            for (offset = 1; offset < (g->width - x); offset++) {
                if (*grid_at(g, x + offset, y) != '#') {
                    continue;
                }

                aligned += check_square(g, x, y, offset);
            }
        }
    }

    return (struct counts){aligned, rotated};
}


int main(void)
{
    struct grid grid = grid_read(stdin);

    grid_print(&grid);

    struct counts counts = solve(&grid);

    DEBUG_LOG("Aligned: %d\n", counts.aligned);
    DEBUG_LOG("Rotated: %d\n", counts.rotated);

    printf("Part 1: %d\n", counts.aligned);
    printf("Part 2: %d\n", counts.aligned + counts.rotated);

    free(grid.data);
    return EXIT_SUCCESS;
}
