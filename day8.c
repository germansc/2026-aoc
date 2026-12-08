/*
 * Advent of Code 2026 - Day 8: Word Pass
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define MAX_SEED 10

struct input {
    char seed[MAX_SEED];
    int seed_len;
    int start;
    int length;
};


static struct input parse_input(FILE *f)
{
    char *line;
    size_t cap;
    ssize_t len;

    struct input result = {0};

    len = getline(&line, &cap, f);
    ASSERT(sscanf(line, "Seed: %10s", result.seed) == 1, "could not read seed");
    result.seed_len = (int)strlen(result.seed);

    len = getline(&line, &cap, f);
    ASSERT(sscanf(line, "Password start: %d", &result.start) == 1, "could not read pass start");

    len = getline(&line, &cap, f);
    ASSERT(sscanf(line, "Password length: %d", &result.length) == 1, "could not read pass len");

    UNUSED(len);
    free(line);
    return result;
}

static int needed_steps(const unsigned long long target)
{
    unsigned long long extension = 0;
    int step = 0;

    while (extension < target) {
        step++;
        extension += step;
    }

    return step;
}

static char *extend(const struct input *in, const int steps)
{
    int extension = steps * (steps + 1) / 2;
    int buffer_len = in->seed_len + extension + 1;

    char *res = calloc(buffer_len, 1);
    ASSERT(res != NULL, "out of memory");
    memcpy(res, in->seed, in->seed_len);

    char *end = res + in->seed_len;
    for (int i = 1; i <= steps; i++) {
        for (int j = 0; j < i; j++) {
            *(end - j) = res[i - 1 + j];
        }

        DEBUG_LOG("step %d: %s\n", i, res);
        end += i + 1;
    }

    return res;
}

// Part 2, trace-back a char at a given index to its position on the initial seed.
static char char_at(const struct input *in, unsigned long long pos)
{
    while (pos >= (unsigned long long)in->seed_len) {
        unsigned long long need = pos - in->seed_len + 1;

        // Smallest n with n*(n+1)/2 >= need.
        unsigned long long lo = 1, hi = 1;
        while (hi * (hi + 1) / 2 < need)
            hi *= 2;

        while (lo < hi) {
            unsigned long long mid = lo + ((hi - lo) / 2);
            if (mid * (mid + 1) / 2 >= need)
                hi = mid;
            else
                lo = mid + 1;
        }

        unsigned long long n = lo;
        unsigned long long prev = in->seed_len + ((n - 1) * n / 2);
        unsigned long long q = pos - prev;

        pos = (2 * n) - 2 - q;
    }

    return in->seed[pos];
}


int main(void)
{
    struct input in = parse_input(stdin);

    int steps = needed_steps(in.start + in.length - in.seed_len);

    DEBUG_LOG("seed: %s (%d)\nstart: %d\nlength: %d\n", in.seed, in.seed_len, in.start, in.length);
    DEBUG_LOG("need %d steps to reach a string that contains index %d\n", steps, in.start + in.length);

    char *extended = extend(&in, steps);

    printf("Part 1: %.*s\n", in.length, extended + in.start - 1);

    free(extended);

    // Part 2... Could be used for part 1 as well now.
    unsigned long long start2 = in.start + 100000000000000;
    steps = needed_steps(start2 + in.length - in.seed_len);

    DEBUG_LOG("need %d steps to reach a string that contains index %d\n", steps, in.start + in.length);

    char pass[20] = {0};
    for (size_t i = 0; i < (size_t)in.length; i++) {
        pass[i] = char_at(&in, 100000000000000 + in.start - 1 + i);
    }

    printf("Part 2: %s\n", pass);

    return EXIT_SUCCESS;
}
