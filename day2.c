/*
 * Advent of Code 2026 - Day 2: Fulminating Farmland
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

/* The six waypoint colors, in walking order. */
enum color {
    RED = 0,
    ORANGE,
    YELLOW,
    GREEN,
    BLUE,
    VIOLET,
    COLOR_LAST,
};

static const char COLOR_CHARS[COLOR_LAST] = {'r', 'o', 'y', 'g', 'b', 'v'};

/* Map a waypoint letter to its position in the color ring. */
static enum color char_to_color(const char c)
{
    for (int i = 0; i < COLOR_LAST; i++) {
        if (COLOR_CHARS[i] == c)
            return (enum color)i;
    }

    DIE("unknown color char: '%c'", c);
}

/* Forward distance to the next waypoint; the same color is a full lap. */
static int distance(const enum color a, const enum color b)
{
    int d = (int)b - (int)a;

    if (d <= 0)
        d += COLOR_LAST;

    return d;
}

/* Maximum distance that can be traveled starting from RED based on the frequency of colors. */
static int max_distance(const size_t counts[COLOR_LAST])
{
    int total = 0;
    enum color current = RED;

    total += 6 * (int)counts[current];

    size_t i;
    for (i = COLOR_LAST - 1; i > 0; i--) {
        if (counts[i] == 0)
            continue;

        total += distance(current, (enum color)i);
        total += COLOR_LAST * ((int)counts[i] - 1);
        current = (enum color)i;
    }

    return total;
}


int main(void)
{
    char *line = NULL;
    ssize_t len = 0;
    size_t cap = 0;

    /* Run part solutions for each line from stdin */
    while ((len = getline(&line, &cap, stdin)) != -1) {
        enum color current = RED;
        size_t counts[COLOR_LAST] = {0};
        int part1 = 0;

        for (ssize_t i = 0; i < len; i++) {
            char c = line[i];
            if (c == '\n' || c == '\r')
                continue;

            enum color next = char_to_color(c);
            counts[next]++;

            part1 += distance(current, next);
            current = next;
        }

        DEBUG_LOG("%zd chars: %.10s%s", len, line, len > 10 ? "..." : "");

        printf("Part 1: %d\n", part1);
        printf("Part 2: %d\n", max_distance(counts));
    }

    if (ferror(stdin))
        DIE("failed to read stdin");

    free(line);
    return EXIT_SUCCESS;
}
