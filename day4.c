/*
 * Advent of Code 2026 - Day 4: Perilous Pier
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>


int check_cycle(const char *code, size_t len, size_t cycle)
{
    size_t r;

    for (r = 0; r < cycle; r++) {
        char last_seen = '?';
        size_t i;

        for (i = r; i < len; i += cycle) {
            if (code[i] == '?')
                continue;

            if (last_seen == '?')
                last_seen = code[i];
            else if (last_seen != code[i])
                return 0;
        }
    }

    return 1;
}


/* Find the smallest repeating cycle for string code of len. */
int find_cycle(const char *code, size_t len)
{
    size_t i;

    for (i = 1; i <= len; i++) {
        if (!check_cycle(code, len, i))
            continue;

        DEBUG_LOG("code %.*s%s (len %zu) -> cycle %zu\n", (int)MIN(16, len), code, len < 16 ? "" : "...", len, i);
        return (int)i;
    }

    return 0;
}


/* Read unitl EOF from FILE into a NUL-terminated buffer; returns the byte count. */
static char *read_all(FILE *f, size_t *size_ptr)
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
    *size_ptr = len;
    return buf;
}


int main(void)
{
    size_t len;
    char *input = read_all(stdin, &len);
    size_t offset;
    int part1 = 0;
    size_t smol_len = 0;
    size_t i;

    /* Part 1: each line is its own barcode. */
    offset = 0;
    while (offset < len) {
        size_t n = strcspn(input + offset, "\n");

        if (n > 0)
            part1 += find_cycle(input + offset, n);

        offset += n;
        if (offset < len)
            offset++; /* skip the newline */
    }

    /* Part 2: drop the line breaks and treat the rest as one barcode. */
    for (i = 0; i < len; i++) {
        if (input[i] != '\n')
            input[smol_len++] = input[i];
    }

    printf("Part 1: %d\n", part1);
    printf("Part 2: %d\n", find_cycle(input, smol_len));

    free(input);
    return EXIT_SUCCESS;
}
