/*
 * Advent of Code 2026 - Day 11: Sprawling Warehouse
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


enum operation {
    OP_ADD,
    OP_SUBTRACT
};

enum condition {
    COND_NONE,
    COND_LESS,
    COND_GREATER
};

struct instruction {
    enum operation operation;
    enum condition condition;
    long long value;
    long long limit;
};

typedef da_t(struct instruction) instruction_list_t;

struct range {
    long long lo;
    long long hi;
};

typedef da_t(struct range) range_list_t;


static struct instruction parse_instruction(char *line)
{
    struct instruction in = {0};
    int end = 0;

    if (sscanf(line, "acc = acc + %lld%n", &in.value, &end) == 1) {
        in.operation = OP_ADD;
    } else {
        ASSERT(sscanf(line, "acc = %lld - acc%n", &in.value, &end) == 1, "could not parse instruction: %s", line);
        in.operation = OP_SUBTRACT;
    }

    char *condition = line + end;

    if (sscanf(condition, " if acc < %lld", &in.limit) == 1)
        in.condition = COND_LESS;
    else if (sscanf(condition, " if acc > %lld", &in.limit) == 1)
        in.condition = COND_GREATER;

    return in;
}


static instruction_list_t read_program(FILE *f)
{
    instruction_list_t program = {0};
    char *line = NULL;
    size_t cap = 0;

    while (getline(&line, &cap, f) >= 0) {
        if (line[0] == '\n' || line[0] == '\0')
            continue;

        da_append(&program, parse_instruction(line));
    }

    free(line);
    return program;
}


static int condition_holds(const struct instruction *in, long long acc)
{
    switch (in->condition) {
    case COND_LESS:
        return acc < in->limit;
    case COND_GREATER:
        return acc > in->limit;
    case COND_NONE:
    default:
        return 1;
    }
}


static long long run_program(const instruction_list_t *program, long long acc)
{
    da_foreach(struct instruction, in, program)
    {
        if (!condition_holds(in, acc))
            continue;

        if (in->operation == OP_ADD)
            acc += in->value;
        else
            acc = in->value - acc;
    }

    return acc;
}


static void range_append(range_list_t *ranges, long long lo, long long hi)
{
    if (lo <= hi)
        da_append(ranges, ((struct range){lo, hi}));
}


static int range_compare(const void *a, const void *b)
{
    const struct range *ra = a;
    const struct range *rb = b;

    if (ra->lo != rb->lo)
        return ra->lo < rb->lo ? -1 : 1;

    return (ra->hi > rb->hi) - (ra->hi < rb->hi);
}


/* Sort and merge overlapping or adjacent integer ranges. */
static void ranges_normalize(range_list_t *ranges)
{
    if (ranges->count == 0)
        return;

    qsort(ranges->items, ranges->count, sizeof(*ranges->items), range_compare);

    size_t write = 0;

    for (size_t i = 0; i < ranges->count; i++) {
        struct range next = ranges->items[i];

        if (write > 0 && next.lo <= ranges->items[write - 1].hi + 1) {
            if (next.hi > ranges->items[write - 1].hi)
                ranges->items[write - 1].hi = next.hi;
        } else {
            ranges->items[write++] = next;
        }
    }

    ranges->count = write;
}


/*
 * Part 2 runs the program backwards: for every instruction, collect the
 * accumulator values whose image lands in the current target range set. */
static unsigned long long count_preimages(const instruction_list_t *program, long long target)
{
    range_list_t current = {0};
    range_list_t next = {0};

    da_append(&current, ((struct range){target, target}));

    for (size_t i = program->count; i-- > 0;) {
        const struct instruction *in = &program->items[i];

        next.count = 0;

        da_foreach(struct range, range, &current)
        {
            long long lo, hi;

            if (in->operation == OP_ADD) {
                lo = range->lo - in->value;
                hi = range->hi - in->value;
            } else {
                lo = in->value - range->hi;
                hi = in->value - range->lo;
            }

            switch (in->condition) {
            case COND_LESS:
                /* Executed: acc < limit. Skipped: the original range. */
                range_append(&next, lo, MIN(hi, in->limit - 1));
                range_append(&next, MAX(range->lo, in->limit), range->hi);
                break;
            case COND_GREATER:
                /* Executed: acc > limit. Skipped: the original range. */
                range_append(&next, MAX(lo, in->limit + 1), hi);
                range_append(&next, range->lo, MIN(range->hi, in->limit));
                break;
            case COND_NONE:
            default:
                range_append(&next, lo, hi);
                break;
            }
        }

        ranges_normalize(&next);
        SWAP(range_list_t, current, next);
    }

    unsigned long long count = 0;

    da_foreach(struct range, range, &current)
    {
        count += (unsigned long long)(range->hi - range->lo + 1);
    }

    da_free(current);
    da_free(next);
    return count;
}


int main(void)
{
    instruction_list_t program = read_program(stdin);
    DEBUG_LOG("Read %zu instructions\n", program.count);

    long long part1 = run_program(&program, 2026);
    printf("Part 1: %lld\n", part1);

    unsigned long long part2 = count_preimages(&program, 2026);
    printf("Part 2: %llu\n", part2);

    da_free(program);
    return EXIT_SUCCESS;
}
