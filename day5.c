/*
 * Advent of Code 2026 - Day 5: Rhythmic Factory
 */

#include "aoc.h"

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define MAX_PRESSES   3
#define MAX_VALUE_LEN 128

/* at most four digits: 0..9999 */
#define MAX_VALUE 10000

enum operation {
    CAT,
    MUL,
    DIV,
    SWP,
    OCT,
    BKS,
};


typedef void (*op_handler)(const void *self, const char *value, char *out, size_t capacity);


struct button {
    char *text;
    enum operation kind;
    char lhs[64];
    char rhs[64];
    op_handler apply;
};

void apply_cat(const void *self, const char *value, char *out, size_t capacity)
{
    const struct button *b = self;
    if (strcmp(value, "0") == 0)
        snprintf(out, capacity, "%s", b->lhs);
    else
        snprintf(out, capacity, "%s%s", value, b->lhs);
}


void apply_mul(const void *self, const char *value, char *out, size_t capacity)
{
    const struct button *b = self;
    unsigned long long u1 = strtoull(value, NULL, 10);
    unsigned long long u2 = strtoull(b->lhs, NULL, 10);

    snprintf(out, capacity, "%llu", u1 * u2);
}


void apply_div(const void *self, const char *value, char *out, size_t capacity)
{
    const struct button *b = self;
    unsigned long long u1 = strtoull(value, NULL, 10);
    unsigned long long u2 = strtoull(b->lhs, NULL, 10);

    snprintf(out, capacity, "%llu", u1 / u2);
}

static void append_chunk(char *out, size_t *o, size_t capacity, const char *src, size_t len)
{
    ASSERT(*o + len < capacity, "replacement overflow");
    memcpy(out + *o, src, len);
    *o += len;
}


void apply_swp(const void *self, const char *value, char *out, size_t capacity)
{
    const struct button *b = self;
    const char *p = value;
    const char *match;
    size_t alen = strlen(b->lhs);
    size_t blen = strlen(b->rhs);
    size_t o = 0;

    ASSERT(alen > 0, "empty replacement pattern");

    while ((match = strstr(p, b->lhs)) != NULL) {
        append_chunk(out, &o, capacity, p, (size_t)(match - p));
        append_chunk(out, &o, capacity, b->rhs, blen);
        p = match + alen;
    }

    append_chunk(out, &o, capacity, p, strlen(p));
    out[o] = '\0';
}


void apply_oct(const void *self, const char *value, char *out, size_t capacity)
{
    UNUSED(self);
    snprintf(out, capacity, "%llo", strtoull(value, NULL, 10));
}


void apply_bks(const void *self, const char *value, char *out, size_t capacity)
{
    UNUSED(self);
    size_t len = strlen(value);
    if (len <= 1)
        snprintf(out, capacity, "0");
    else
        snprintf(out, capacity, "%.*s", (int)(len - 1), value);
}


static struct button parse_button(char *tok)
{
    struct button b = {.text = tok};
    size_t len = strlen(tok);
    char inner[64];

    ASSERT(len >= 3 && tok[0] == '[' && tok[len - 1] == ']', "invalid button '%s'", tok);
    ASSERT(len - 2 < sizeof inner, "button '%s' is too long", tok);

    memcpy(inner, tok + 1, len - 2);
    inner[len - 2] = '\0';

    if (strcmp(inner, "oct") == 0) {
        b.kind = OCT;
        b.apply = apply_oct;
    } else if (strcmp(inner, "bksp") == 0) {
        b.kind = BKS;
        b.apply = apply_bks;
    } else if (inner[0] == '*') {
        b.kind = MUL;
        b.apply = apply_mul;
        snprintf(b.lhs, sizeof b.lhs, "%s", inner + 1);
    } else if (inner[0] == '/') {
        b.kind = DIV;
        b.apply = apply_div;
        snprintf(b.lhs, sizeof b.lhs, "%s", inner + 1);
    } else {
        char *arrow = strstr(inner, "->");

        if (arrow != NULL) {
            b.kind = SWP;
            b.apply = apply_swp;
            *arrow = '\0';
            snprintf(b.lhs, sizeof b.lhs, "%s", inner);
            snprintf(b.rhs, sizeof b.rhs, "%s", arrow + 2);
        } else {
            b.kind = CAT;
            b.apply = apply_cat;
            snprintf(b.lhs, sizeof b.lhs, "%s", inner);
        }
    }

    return b;
}


struct entry {
    int value;
    int depth;
};


static unsigned long long sum_reachable(const struct button *buttons, size_t nbuttons, int max_depth)
{
    unsigned char visited[MAX_VALUE] = {0};
    struct entry queue[MAX_VALUE];
    size_t head = 0;
    size_t tail = 0;
    unsigned long long sum = 0;
    char current[16];
    char next[MAX_VALUE_LEN];

    visited[0] = 1;
    queue[tail++] = (struct entry){0, 0};

    while (head < tail) {
        struct entry e = queue[head++];
        size_t i;

        sum += (unsigned long long)e.value;

        if (e.depth >= max_depth)
            continue;

        snprintf(current, sizeof current, "%d", e.value);

        for (i = 0; i < nbuttons; i++) {
            unsigned long long next_value;

            buttons[i].apply(&buttons[i], current, next, sizeof next);
            next_value = strtoull(next, NULL, 10);

            /* A button that would overflow the screen does nothing. */
            if (next_value >= MAX_VALUE)
                continue;

            if (!visited[next_value]) {
                visited[next_value] = 1;
                queue[tail++] = (struct entry){(int)next_value, e.depth + 1};
            }
        }
    }

    return sum;
}


int main(void)
{
    char *line = NULL;
    ssize_t len = 0;
    size_t cap = 0;
    size_t nbuttons = 0;
    size_t buttons_cap = 8;
    struct button *buttons;
    char *tok;

    len = getline(&line, &cap, stdin);
    ASSERT(len > 0, "failed to read input!");

    buttons = malloc(buttons_cap * sizeof(struct button));
    if (buttons == NULL)
        DIE("out of memory");

    for (tok = strtok(line, " \r\n"); tok != NULL; tok = strtok(NULL, " \r\n")) {
        if (nbuttons == buttons_cap) {
            buttons_cap *= 2;
            struct button *tmp;
            tmp = realloc(buttons, buttons_cap * sizeof(struct button));
            if (tmp == NULL)
                DIE("out of memory");
            buttons = tmp;
        }

        buttons[nbuttons] = parse_button(tok);
        DEBUG_LOG("Button %zu: %s -> kind %u\n", nbuttons, buttons[nbuttons].text, buttons[nbuttons].kind);
        nbuttons++;
    }

    printf("Part 1: %llu\n", sum_reachable(buttons, nbuttons, MAX_PRESSES));
    printf("Part 2: %llu\n", sum_reachable(buttons, nbuttons, INT_MAX));

    free(buttons);
    free(line);
    return EXIT_SUCCESS;
}
