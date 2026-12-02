/*
 * Advent of Code 2026 - Day 1: Dusty Shed
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

/* Sized from the line count of the puzzle input. */
#define MAX_ITEMS         (2048)
#define INPUT_LINE_LENGTH (8)


/* One container ID and how many times it has been seen. */
struct item {
    int id;
    int count;
};


/* Fixed-capacity frequency table of every distinct ID parsed so far. */
struct list {
    struct item items[MAX_ITEMS];
    size_t length;
} glist;


/* Count one occurrence of value, appending it to the table on first sight. */
void add_or_count(const int value)
{
    size_t i;
    struct item *item_ptr;
    for (i = 0; i < glist.length; i++) {
        item_ptr = &glist.items[i];
        if (item_ptr->id == value) {
            item_ptr->count++;
            return;
        }
    }

    ASSERT(glist.length < MAX_ITEMS, "full list");

    item_ptr = &glist.items[glist.length++];
    item_ptr->id = value;
    item_ptr->count = 1;
}


/* qsort comparator: order items by ascending occurrence count. */
int cmp_items_by_count(const void *left, const void *right)
{
    const struct item *a = left;
    const struct item *b = right;

    return a->count - b->count;
}


/* Read IDs from stdin, then print the products for parts 1 and 2. */
int main(void)
{
    char line[INPUT_LINE_LENGTH];
    struct item *top;
    struct item *bot;
    int part1;
    int part2;

    /* Parse input */
    while (fgets(line, INPUT_LINE_LENGTH, stdin) != NULL) {
        int value;
        if (sscanf(line, "%d", &value) != 1) {
            fprintf(stderr, "could not parse input line '%s'\n", line);
            return EXIT_FAILURE;
        }

        add_or_count(value);
    }

    ASSERT(glist.length >= 3, "not enough elements on list.");

    qsort(glist.items, glist.length, sizeof(struct item), cmp_items_by_count);

    /* Part 1 */
    top = &glist.items[glist.length - 1];
    fprintf(stderr,
            "contraptions: %d (%d) | gizmos: %d (%d) | apparatuses: %d (%d)\n",
            top->id,
            top->count,
            (top - 1)->id,
            (top - 1)->count,
            (top - 2)->id,
            (top - 2)->count);

    part1 = (top->id) * (top - 1)->id * (top - 2)->id;

    printf("Part 1: %d\n", part1);

    /* Part 2 */
    bot = &glist.items[0];
    fprintf(stderr,
            "thingamabobs: %d (%d) | thingamajigs: %d (%d) | screws: %d (%d)\n",
            bot->id,
            bot->count,
            (bot + 1)->id,
            (bot + 1)->count,
            (bot + 2)->id,
            (bot + 2)->count);

    part2 = (bot->id) * (bot + 1)->id * (bot + 2)->id;

    printf("Part 2: %d\n", part2);

    return 0;
}
