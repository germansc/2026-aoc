/*
 * Advent of Code 2026 - Day 9: Peaceful Parlolr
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

static inline int grid_in(const struct grid *g, ptrdiff_t x, ptrdiff_t y)
{
    return (x >= 0 && x < g->width) && (y >= 0 && y < g->height);
}

struct trace {
    char type;
    int x;
    int y;
    unsigned long time;
};

typedef da_t(struct trace) trace_list_t;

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

enum direction {
    NORTH,
    SOUTH,
    EAST,
    WEST
};

static int can_go(const int x, const int y, const enum direction to, const struct grid *g, int allow_unknown)
{
    int next_x = x, next_y = y;

    switch (to) {
    case NORTH:
        next_y -= 1;
        break;
    case SOUTH:
        next_y += 1;
        break;
    case WEST:
        next_x -= 1;
        break;
    case EAST:
        next_x += 1;
        break;
    }

    if (!grid_in(g, next_x, next_y))
        return 0;

    char next_cell = *grid_at(g, next_x, next_y);

    if (next_cell == '.')
        return allow_unknown;

    switch (to) {
    case NORTH:
        return (next_cell == '|') || (next_cell == '7') || (next_cell == 'F');
        break;
    case SOUTH:
        return (next_cell == '|') || (next_cell == 'J') || (next_cell == 'L');
        break;
    case WEST:
        return (next_cell == '-') || (next_cell == 'F') || (next_cell == 'L');
        break;
    case EAST:
        return (next_cell == '-') || (next_cell == '7') || (next_cell == 'J');
        break;
    default:
        return 0;
    }
}

static unsigned long trace_base(char type)
{
    switch (type) {
    case '|':
        return 2;
    case '-':
        return 3;
    case 'F':
        return 5;
    case '7':
        return 7;
    case 'L':
        return 11;
    case 'J':
        return 13;
    default:
        return 0;
    }
}

static struct trace make_trace(int x, int y, int can_north, int can_south, int can_east, int can_west)
{
    struct trace t;
    t.x = x;
    t.y = y;

    ASSERT(can_north + can_south + can_east + can_west == 2, "too many directions!");

    if (can_north && can_south) {
        t.type = '|';
    } else if (can_east && can_west) {
        t.type = '-';
    } else if (can_east && can_south) {
        t.type = 'F';
    } else if (can_west && can_south) {
        t.type = '7';
    } else if (can_north && can_east) {
        t.type = 'L';
    } else {
        t.type = 'J';
    }

    t.time = trace_base(t.type) * (1 + (x * 1000) + y);

    return t;
}

/* Part 1 */
static trace_list_t solve_solveable(struct grid *g)
{
    trace_list_t list = {0};

    int replaced = -1;
    while (replaced != 0) {
        replaced = 0;
        DEBUG_LOG("new replace round!\n");

        for (int y = 0; y < g->height; y++) {
            for (int x = 0; x < g->width; x++) {
                char *p = grid_at(g, x, y);
                if (*p != '.')
                    continue;

                int east = can_go(x, y, EAST, g, 1);
                int west = can_go(x, y, WEST, g, 1);
                int north = can_go(x, y, NORTH, g, 1);
                int south = can_go(x, y, SOUTH, g, 1);

                int forced_east = can_go(x, y, EAST, g, 0);
                int forced_west = can_go(x, y, WEST, g, 0);
                int forced_north = can_go(x, y, NORTH, g, 0);
                int forced_south = can_go(x, y, SOUTH, g, 0);

                int possible = east + west + south + north;
                int forced = forced_north + forced_south + forced_east + forced_west;

                /* A tile is determined when either only two directions are
                 * possible at all, or two are already forced by known
                 * neighbours (any extra '.' must then not connect). */
                if (forced == 2 || possible == 2) {
                    int use_north = forced == 2 ? forced_north : north;
                    int use_south = forced == 2 ? forced_south : south;
                    int use_east = forced == 2 ? forced_east : east;
                    int use_west = forced == 2 ? forced_west : west;

                    struct trace t = make_trace(x, y, use_north, use_south, use_east, use_west);
                    da_append(&list, t);
                    replaced++;

                    *p = t.type;
                    DEBUG_LOG("at (%d,%d) [N:%d,E:%d,S:%d,W:%d] -> %c\n", x, y, north, east, south, west, t.type);
                }
            }
        }
    }

    return list;
}


/* Connections of a known tile as a bitmask over enum direction. */
static int trace_mask(char type)
{
    switch (type) {
    case '|':
        return (1 << NORTH) | (1 << SOUTH);
    case '-':
        return (1 << EAST) | (1 << WEST);
    case 'F':
        return (1 << SOUTH) | (1 << EAST);
    case '7':
        return (1 << SOUTH) | (1 << WEST);
    case 'L':
        return (1 << NORTH) | (1 << EAST);
    case 'J':
        return (1 << NORTH) | (1 << WEST);
    default:
        return 0;
    }
}

static char trace_from_mask(int mask)
{
    switch (mask) {
    case (1 << NORTH) | (1 << SOUTH):
        return '|';
    case (1 << EAST) | (1 << WEST):
        return '-';
    case (1 << SOUTH) | (1 << EAST):
        return 'F';
    case (1 << SOUTH) | (1 << WEST):
        return '7';
    case (1 << NORTH) | (1 << EAST):
        return 'L';
    case (1 << NORTH) | (1 << WEST):
        return 'J';
    default:
        return '?';
    }
}

/*
 * Part 2 is a connection-constrained subgraph problem: every non-obstacle cell
 * needs exactly two connecting edges, and those edges have to form one whole cycle.
 */
enum trail_kind {
    TRAIL_EDGE,
    TRAIL_UNKNOWN,
    TRAIL_ON,
    TRAIL_PARENT,
    TRAIL_SIZE
};

struct trail_entry {
    enum trail_kind kind;
    int a;
    int b;
};

typedef da_t(struct trail_entry) trail_list_t;

struct loop_solver {
    int n;
    int m;
    int *edge_u;
    int *edge_v;
    int *incident_edge; /* n * 4 */
    signed char *incident_dir;
    int *incident_count;
    signed char *edge_state; /* 0 unknown, 1 on, -1 off */
    int *degree_on;
    int *degree_unknown;
    int *parent;
    int *size;
    int *queue;
    int queue_count;
    trail_list_t trail;
};

static int loop_find(struct loop_solver *s, int a)
{
    while (s->parent[a] != a)
        a = s->parent[a];
    return a;
}

static void trail_push(struct loop_solver *s, enum trail_kind kind, int a, int b)
{
    da_append(&s->trail, ((struct trail_entry){kind, a, b}));
}

static int loop_set_edge(struct loop_solver *s, int e, int value)
{
    if (s->edge_state[e] == value)
        return 0;
    if (s->edge_state[e] != 0)
        return -1;

    s->edge_state[e] = value;
    trail_push(s, TRAIL_EDGE, e, 0);

    int u = s->edge_u[e];
    int v = s->edge_v[e];

    s->degree_unknown[u]--;
    trail_push(s, TRAIL_UNKNOWN, u, 0);
    s->degree_unknown[v]--;
    trail_push(s, TRAIL_UNKNOWN, v, 0);

    if (value == 1) {
        s->degree_on[u]++;
        trail_push(s, TRAIL_ON, u, 0);
        s->degree_on[v]++;
        trail_push(s, TRAIL_ON, v, 0);

        int ru = loop_find(s, u);
        int rv = loop_find(s, v);

        if (ru == rv) {
            /* This edge closes a cycle: it must already contain every cell. */
            if (s->size[ru] != s->n)
                return -1;
        } else {
            if (s->size[ru] < s->size[rv]) {
                int tmp = ru;
                ru = rv;
                rv = tmp;
            }
            s->parent[rv] = ru;
            trail_push(s, TRAIL_PARENT, rv, 0);
            trail_push(s, TRAIL_SIZE, ru, s->size[ru]);
            s->size[ru] += s->size[rv];
        }
    }

    s->queue[s->queue_count++] = u;
    s->queue[s->queue_count++] = v;
    return 0;
}

static void loop_undo(struct loop_solver *s, size_t mark)
{
    while (s->trail.count > mark) {
        struct trail_entry t = s->trail.items[--s->trail.count];

        switch (t.kind) {
        case TRAIL_EDGE:
            s->edge_state[t.a] = 0;
            break;
        case TRAIL_UNKNOWN:
            s->degree_unknown[t.a]++;
            break;
        case TRAIL_ON:
            s->degree_on[t.a]--;
            break;
        case TRAIL_PARENT:
            s->parent[t.a] = t.a;
            break;
        case TRAIL_SIZE:
            s->size[t.a] = t.b;
            break;
        }
    }
}

static int loop_propagate(struct loop_solver *s)
{
    while (s->queue_count > 0) {
        int c = s->queue[--s->queue_count];

        if (s->degree_on[c] > 2 || s->degree_on[c] + s->degree_unknown[c] < 2)
            return -1;

        int base = c * 4;
        if (s->degree_on[c] == 2) {
            /* Saturated: every remaining incident edge must stay off. */
            for (int i = 0; i < s->incident_count[c]; i++) {
                int e = s->incident_edge[base + i];
                if (s->edge_state[e] == 0 && loop_set_edge(s, e, -1) != 0)
                    return -1;
            }
        } else if (s->degree_on[c] + s->degree_unknown[c] == 2) {
            /* Exactly enough left: every remaining incident edge must be on. */
            for (int i = 0; i < s->incident_count[c]; i++) {
                int e = s->incident_edge[base + i];
                if (s->edge_state[e] == 0 && loop_set_edge(s, e, 1) != 0)
                    return -1;
            }
        }
    }

    return 0;
}

static int loop_choose_edge(struct loop_solver *s)
{
    int best = -1;
    int best_unknown = s->n + 1;
    int best_on = -1;

    for (int c = 0; c < s->n; c++) {
        int unknown = s->degree_unknown[c];
        if (unknown == 0)
            continue;
        if (unknown < best_unknown || (unknown == best_unknown && s->degree_on[c] > best_on)) {
            best = c;
            best_unknown = unknown;
            best_on = s->degree_on[c];
        }
    }

    if (best < 0)
        return -1;

    int base = best * 4;
    for (int i = 0; i < s->incident_count[best]; i++) {
        int e = s->incident_edge[base + i];
        if (s->edge_state[e] == 0)
            return e;
    }

    return -1;
}

static int loop_search(struct loop_solver *s)
{
    int e = loop_choose_edge(s);
    if (e < 0)
        return 1;

    size_t mark = s->trail.count;

    s->queue_count = 0;
    if (loop_set_edge(s, e, 1) == 0 && loop_propagate(s) == 0 && loop_search(s))
        return 1;
    loop_undo(s, mark);

    s->queue_count = 0;
    if (loop_set_edge(s, e, -1) == 0 && loop_propagate(s) == 0 && loop_search(s))
        return 1;
    loop_undo(s, mark);

    return 0;
}

static void add_incident(struct loop_solver *s, int cell, int dir, int e)
{
    int slot = cell * 4 + s->incident_count[cell]++;
    s->incident_edge[slot] = e;
    s->incident_dir[slot] = (signed char)dir;
}

static int recursive_fix(struct grid *g)
{
    static const int dx[4] = {0, 0, 1, -1};
    static const int dy[4] = {-1, 1, 0, 0};
    static const enum direction opposite[4] = {SOUTH, NORTH, WEST, EAST};

    int w = (int)g->width;
    int h = (int)g->height;

    int *index = malloc((size_t)w * h * sizeof(*index));
    ASSERT(index != NULL, "out of memory");
    for (int i = 0; i < w * h; i++)
        index[i] = -1;

    int n = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (*grid_at(g, x, y) != '#')
                index[y * w + x] = n++;

    struct loop_solver s = {0};
    s.n = n;
    s.edge_u = malloc((size_t)(2 * n + 1) * sizeof(*s.edge_u));
    s.edge_v = malloc((size_t)(2 * n + 1) * sizeof(*s.edge_v));
    s.incident_edge = malloc((size_t)n * 4 * sizeof(*s.incident_edge));
    s.incident_dir = malloc((size_t)n * 4 * sizeof(*s.incident_dir));
    s.incident_count = calloc((size_t)n, sizeof(*s.incident_count));
    ASSERT(s.edge_u && s.edge_v && s.incident_edge && s.incident_dir && s.incident_count, "out of memory");

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int c = index[y * w + x];
            if (c < 0)
                continue;

            /* Only EAST and SOUTH so each edge is created once. */
            static const enum direction forward[2] = {EAST, SOUTH};
            for (int k = 0; k < 2; k++) {
                enum direction dir = forward[k];
                int nx = x + dx[dir];
                int ny = y + dy[dir];
                if (nx < 0 || nx >= w || ny < 0 || ny >= h)
                    continue;

                int other = index[ny * w + nx];
                if (other < 0)
                    continue;

                int e = s.m++;
                s.edge_u[e] = c;
                s.edge_v[e] = other;
                add_incident(&s, c, dir, e);
                add_incident(&s, other, opposite[dir], e);
            }
        }
    }

    s.edge_state = calloc((size_t)s.m, sizeof(*s.edge_state));
    s.degree_on = calloc((size_t)n, sizeof(*s.degree_on));
    s.degree_unknown = malloc((size_t)n * sizeof(*s.degree_unknown));
    s.parent = malloc((size_t)n * sizeof(*s.parent));
    s.size = malloc((size_t)n * sizeof(*s.size));
    s.queue = malloc((size_t)(2 * s.m + n + 16) * sizeof(*s.queue));
    ASSERT(s.edge_state && s.degree_on && s.degree_unknown && s.parent && s.size && s.queue, "out of memory");

    for (int c = 0; c < n; c++) {
        s.degree_unknown[c] = s.incident_count[c];
        s.parent[c] = c;
        s.size[c] = 1;
    }

    int ok = 1;
    s.queue_count = 0;
    for (int y = 0; y < h && ok; y++) {
        for (int x = 0; x < w && ok; x++) {
            char type = *grid_at(g, x, y);
            if (type == '.' || type == '#')
                continue;

            int mask = trace_mask(type);
            int c = index[y * w + x];
            int base = c * 4;
            for (int i = 0; i < s.incident_count[c]; i++) {
                int dir = s.incident_dir[base + i];
                int want = (mask & (1 << dir)) ? 1 : -1;
                if (loop_set_edge(&s, s.incident_edge[base + i], want) != 0) {
                    ok = 0;
                    break;
                }
            }
        }
    }

    if (ok && loop_propagate(&s) != 0)
        ok = 0;
    if (ok && !loop_search(&s))
        ok = 0;

    if (ok) {
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int c = index[y * w + x];
                if (c < 0)
                    continue;

                int mask = 0;
                int base = c * 4;
                for (int i = 0; i < s.incident_count[c]; i++)
                    if (s.edge_state[s.incident_edge[base + i]] == 1)
                        mask |= 1 << s.incident_dir[base + i];

                *grid_at(g, x, y) = trace_from_mask(mask);
            }
        }
    }

    free(index);
    free(s.edge_u);
    free(s.edge_v);
    free(s.incident_edge);
    free(s.incident_dir);
    free(s.incident_count);
    free(s.edge_state);
    free(s.degree_on);
    free(s.degree_unknown);
    free(s.parent);
    free(s.size);
    free(s.queue);
    da_free(s.trail);

    return ok;
}


int main(void)
{
    struct grid grid = grid_read(stdin);
    DEBUG_LOG("Grid size (%ldx%ld)\n", grid.width, grid.height);

    trace_list_t placed = solve_solveable(&grid);

    DEBUG_LOG("Placed %lu traces into the grid\n", placed.count);

    unsigned long long part1 = 0;
    unsigned long long part2 = 0;

    for (int y = 0; y < grid.height; y++) {
        for (int x = 0; x < grid.width; x++) {
            unsigned long base = trace_base(*grid_at(&grid, x, y));
            if (base)
                part1 += base * (unsigned long long)(1 + (x * 1000) + y);
        }
    }

    printf("Part 1: %llu\n", part1);


    if (!recursive_fix(&grid))
        DIE("could not repair the board into a single loop");

    for (int y = 0; y < grid.height; y++) {
        for (int x = 0; x < grid.width; x++) {
            unsigned long base = trace_base(*grid_at(&grid, x, y));
            if (base)
                part2 += base * (unsigned long long)(1 + (x * 1000) + y);
        }
    }

    printf("Part 2: %llu\n", part2);

    free(grid.data);
    da_free(placed);
    return EXIT_SUCCESS;
}
