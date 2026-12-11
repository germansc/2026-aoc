/*
 * Advent of Code 2026 - Day 10: Peaceful Parlolr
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


static inline char *grid_at(const struct grid *g, ptrdiff_t x, ptrdiff_t y)
{
    return &g->data[(y * g->stride) + x];
}


static inline int grid_in(const struct grid *g, ptrdiff_t x, ptrdiff_t y)
{
    return (x >= 0 && x < g->width) && (y >= 0 && y < g->height);
}


typedef da_t(struct grid) grid_list_t;


/* Build a grid from a text block; the buffer includes the newline chars. */
static struct grid grid_parse(char *buf, size_t len)
{
    ssize_t width = (ssize_t)strcspn(buf, "\n");
    ssize_t height = 0;
    ssize_t stride = width + 1;
    char *p;

    for (p = buf; p < buf + len; p++) {
        if (*p == '\n') {
            height++;
        }
    }

    if (len > 0 && buf[len - 1] != '\n') {
        height++;
    }

    return (struct grid){buf, width, height, stride};
}


/* Read all of stdin, splitting blank-line separated blocks into grids. */
static grid_list_t grids_read(FILE *f)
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

    grid_list_t grids = {0};
    char *start = buf;
    char *end = buf + len;

    while (start < end) {
        char *sep = strstr(start, "\n\n");
        size_t grid_len = sep ? (size_t)(sep - start) : (size_t)(end - start);

        if (grid_len > 0) {
            char *data = malloc(grid_len + 1);
            if (!data)
                DIE("out of memory");
            memcpy(data, start, grid_len);
            data[grid_len] = '\0';
            da_append(&grids, grid_parse(data, grid_len));
        }

        if (!sep)
            break;
        start = sep + 2;
    }

    free(buf);
    return grids;
}


typedef da_t(int) step_list;


static step_list solve_grid(const struct grid *g)
{
    step_list steps = {0};
    da_t(int) starts = {0};

    for (int i = 0; i < (g->height * g->stride); i++) {
        if (g->data[i] == '@')
            da_append(&starts, i);
    }

    DEBUG_LOG("Found %zu robots on grid (%ldx%ld)\n", starts.count, g->width, g->height);

    // Solve each start by BFS.
    char visited[g->height * g->stride];
    da_t(int) queue = {0};

    da_foreach(int, start, &starts)
    {
        int count = 0;
        int found = 0;
        size_t head = 0;

        queue.count = 0;
        memset(visited, 0, g->height * g->stride);

        visited[*start] = 1;
        da_append(&queue, *start);

        while (head < queue.count && !found) {
            size_t level_end = queue.count;

            while (head < level_end) {
                int idx = queue.items[head++];
                ptrdiff_t x = idx % g->stride;
                ptrdiff_t y = idx / g->stride;
                int next[4];
                size_t n = 0;

                if (*grid_at(g, x, y) == 'S') {
                    found = 1;
                    break;
                }

                if (x > 0)
                    next[n++] = idx - 1;
                if (x + 1 < g->width)
                    next[n++] = idx + 1;
                if (y > 0)
                    next[n++] = idx - (int)g->stride;
                if (y + 1 < g->height)
                    next[n++] = idx + (int)g->stride;

                for (size_t i = 0; i < n; i++) {
                    int ni = next[i];

                    if (!visited[ni] && g->data[ni] != '#') {
                        visited[ni] = 1;
                        da_append(&queue, ni);
                    }
                }
            }

            if (!found)
                count++;
        }

        if (!found)
            count = -1;

        DEBUG_LOG("robot reaches the safespace in %d steps\n", count);
        da_append(&steps, count);
    }

    da_free(queue);
    da_free(starts);
    return steps;
}


struct robot {
    int *cells;
    int *next;
    int *dist;
    int count;
    int start;
    int goal;
};


static void robots_free(struct robot *robots, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        free(robots[i].cells);
        free(robots[i].next);
        free(robots[i].dist);
    }

    free(robots);
}


/* Discover one robot's reachable component and precompute its moves. */
static struct robot robot_read(const struct grid *g, int start_flat, int *cell_id)
{
    size_t grid_size = (size_t)(g->height * g->stride);
    da_t(int) cells = {0};
    struct robot robot = {0};

    for (size_t i = 0; i < grid_size; i++)
        cell_id[i] = -1;

    da_append(&cells, start_flat);
    cell_id[start_flat] = 0;

    for (size_t head = 0; head < cells.count; head++) {
        int flat = cells.items[head];
        ptrdiff_t x = flat % g->stride;
        ptrdiff_t y = flat / g->stride;
        int next[4] = {flat + 1, flat - 1, flat + (int)g->stride, flat - (int)g->stride};
        int valid[4] = {x + 1 < g->width, x > 0, y + 1 < g->height, y > 0};

        for (int dir = 0; dir < 4; dir++) {
            if (!valid[dir])
                continue;

            int ni = next[dir];

            if (cell_id[ni] < 0 && g->data[ni] != '#') {
                cell_id[ni] = (int)cells.count;
                da_append(&cells, ni);
            }
        }
    }

    robot.count = (int)cells.count;
    robot.start = 0;
    robot.cells = malloc(cells.count * sizeof(*robot.cells));
    robot.next = malloc(4 * cells.count * sizeof(*robot.next));
    robot.dist = malloc(cells.count * sizeof(*robot.dist));
    if (!robot.cells || !robot.next || !robot.dist)
        DIE("out of memory");

    memcpy(robot.cells, cells.items, cells.count * sizeof(*robot.cells));

    int goal_count = 0;

    for (int i = 0; i < robot.count; i++) {
        int flat = robot.cells[i];
        ptrdiff_t x = flat % g->stride;
        ptrdiff_t y = flat / g->stride;
        int next[4] = {flat + 1, flat - 1, flat + (int)g->stride, flat - (int)g->stride};
        int valid[4] = {x + 1 < g->width, x > 0, y + 1 < g->height, y > 0};

        if (g->data[flat] == 'S') {
            robot.goal = i;
            goal_count++;
        }

        for (int dir = 0; dir < 4; dir++) {
            int ni = i;

            if (valid[dir] && cell_id[next[dir]] >= 0)
                ni = cell_id[next[dir]];

            robot.next[(dir * robot.count) + i] = ni;
        }
    }

    ASSERT(goal_count == 1, "expected exactly one shelter per robot, got %d", goal_count);

    for (int i = 0; i < robot.count; i++)
        robot.dist[i] = -1;

    int *queue = malloc(robot.count * sizeof(*queue));
    if (!queue)
        DIE("out of memory");

    size_t head = 0;
    size_t tail = 0;

    robot.dist[robot.goal] = 0;
    queue[tail++] = robot.goal;

    while (head < tail) {
        int id = queue[head++];
        int flat = robot.cells[id];
        ptrdiff_t x = flat % g->stride;
        ptrdiff_t y = flat / g->stride;
        int next[4] = {flat + 1, flat - 1, flat + (int)g->stride, flat - (int)g->stride};
        int valid[4] = {x + 1 < g->width, x > 0, y + 1 < g->height, y > 0};

        for (int dir = 0; dir < 4; dir++) {
            if (!valid[dir])
                continue;

            int ni = cell_id[next[dir]];

            if (ni >= 0 && robot.dist[ni] < 0) {
                robot.dist[ni] = robot.dist[id] + 1;
                queue[tail++] = ni;
            }
        }
    }

    free(queue);
    da_free(cells);
    return robot;
}


static int broadcast_heuristic(const struct robot *robots, const int *digits, size_t count)
{
    int max_dist = 0;
    int sum_dist = 0;

    for (size_t i = 0; i < count; i++) {
        int dist = robots[i].dist[digits[i]];

        max_dist = MAX(max_dist, dist);
        sum_dist += dist;
    }

    int average = (sum_dist + (int)count - 1) / (int)count;
    return MAX(max_dist, average);
}


struct search_node {
    unsigned long long state;
    int g;
    int f;
};

typedef da_t(struct search_node) node_list_t;


static void heap_push(node_list_t *heap, struct search_node node)
{
    da_append(heap, node);

    size_t i = heap->count - 1;

    while (i > 0) {
        size_t parent = (i - 1) / 2;

        if (heap->items[parent].f <= heap->items[i].f)
            break;

        SWAP(struct search_node, heap->items[parent], heap->items[i]);
        i = parent;
    }
}


static struct search_node heap_pop(node_list_t *heap)
{
    struct search_node root = heap->items[0];

    heap->count--;
    if (heap->count == 0)
        return root;

    heap->items[0] = heap->items[heap->count];

    size_t i = 0;

    for (;;) {
        size_t left = (2 * i) + 1;
        size_t right = left + 1;
        size_t smallest = i;

        if (left < heap->count && heap->items[left].f < heap->items[smallest].f)
            smallest = left;
        if (right < heap->count && heap->items[right].f < heap->items[smallest].f)
            smallest = right;
        if (smallest == i)
            break;

        SWAP(struct search_node, heap->items[i], heap->items[smallest]);
        i = smallest;
    }

    return root;
}


struct state_map {
    unsigned long long *keys;
    int *values;
    unsigned char *used;
    size_t capacity;
    size_t count;
};


static size_t state_hash(unsigned long long key)
{
    key ^= key >> 30;
    key *= 0xbf58476d1ce4e5b9ULL;
    key ^= key >> 27;
    key *= 0x94d049bb133111ebULL;
    key ^= key >> 31;
    return (size_t)key;
}


static void state_map_init(struct state_map *map)
{
    map->capacity = 1024;
    map->count = 0;
    map->keys = malloc(map->capacity * sizeof(*map->keys));
    map->values = malloc(map->capacity * sizeof(*map->values));
    map->used = calloc(map->capacity, sizeof(*map->used));
    if (!map->keys || !map->values || !map->used)
        DIE("out of memory");
}


static void state_map_free(struct state_map *map)
{
    free(map->keys);
    free(map->values);
    free(map->used);
}


static int state_map_get(const struct state_map *map, unsigned long long key, int *value)
{
    size_t mask = map->capacity - 1;
    size_t i = state_hash(key) & mask;

    while (map->used[i]) {
        if (map->keys[i] == key) {
            *value = map->values[i];
            return 1;
        }

        i = (i + 1) & mask;
    }

    return 0;
}


static void state_map_grow(struct state_map *map);


static void state_map_set(struct state_map *map, unsigned long long key, int value)
{
    if ((map->count + 1) * 10 >= map->capacity * 7)
        state_map_grow(map);

    size_t mask = map->capacity - 1;
    size_t i = state_hash(key) & mask;

    while (map->used[i]) {
        if (map->keys[i] == key) {
            map->values[i] = value;
            return;
        }

        i = (i + 1) & mask;
    }

    map->used[i] = 1;
    map->keys[i] = key;
    map->values[i] = value;
    map->count++;
}


static void state_map_grow(struct state_map *map)
{
    size_t old_capacity = map->capacity;
    unsigned long long *old_keys = map->keys;
    int *old_values = map->values;
    unsigned char *old_used = map->used;

    map->capacity *= 2;
    map->count = 0;
    map->keys = malloc(map->capacity * sizeof(*map->keys));
    map->values = malloc(map->capacity * sizeof(*map->values));
    map->used = calloc(map->capacity, sizeof(*map->used));
    if (!map->keys || !map->values || !map->used)
        DIE("out of memory");

    for (size_t i = 0; i < old_capacity; i++) {
        if (old_used[i])
            state_map_set(map, old_keys[i], old_values[i]);
    }

    free(old_keys);
    free(old_values);
    free(old_used);
}


/* Shortest broadcast instruction sequence for all robots in one grid. */
static int solve_grid_broadcast(const struct grid *g)
{
    da_t(int) starts = {0};
    size_t grid_size = (size_t)(g->height * g->stride);

    for (size_t i = 0; i < grid_size; i++) {
        if (g->data[i] == '@')
            da_append(&starts, (int)i);
    }

    size_t robot_count = starts.count;
    DEBUG_LOG("Broadcasting to %zu robots\n", robot_count);

    if (robot_count == 0) {
        da_free(starts);
        return 0;
    }

    int *cell_id = malloc(grid_size * sizeof(*cell_id));
    struct robot *robots = calloc(robot_count, sizeof(*robots));
    if (!cell_id || !robots)
        DIE("out of memory");

    for (size_t i = 0; i < robot_count; i++)
        robots[i] = robot_read(g, starts.items[i], cell_id);

    free(cell_id);
    da_free(starts);

    unsigned long long *weights = malloc(robot_count * sizeof(*weights));
    int *digits = malloc(robot_count * sizeof(*digits));
    int *next_digits = malloc(robot_count * sizeof(*next_digits));
    if (!weights || !digits || !next_digits)
        DIE("out of memory");

    unsigned long long start_state = 0;
    unsigned long long goal_state = 0;
    unsigned long long weight = 1;

    for (size_t i = 0; i < robot_count; i++) {
        weights[i] = weight;
        start_state += (unsigned long long)robots[i].start * weight;
        goal_state += (unsigned long long)robots[i].goal * weight;
        digits[i] = robots[i].start;
        weight *= (unsigned long long)robots[i].count;
    }

    struct state_map seen = {0};
    node_list_t heap = {0};

    state_map_init(&seen);
    state_map_set(&seen, start_state, 0);
    heap_push(&heap, (struct search_node){start_state, 0, broadcast_heuristic(robots, digits, robot_count)});

    int answer = -1;

    while (heap.count > 0) {
        struct search_node node = heap_pop(&heap);

        int best_g;
        if (!state_map_get(&seen, node.state, &best_g) || best_g != node.g)
            continue;

        if (node.state == goal_state) {
            answer = node.g;
            break;
        }

        unsigned long long rest = node.state;
        for (size_t i = 0; i < robot_count; i++) {
            digits[i] = (int)(rest % (unsigned long long)robots[i].count);
            rest /= (unsigned long long)robots[i].count;
        }

        for (int dir = 0; dir < 4; dir++) {
            unsigned long long next_state = 0;

            for (size_t i = 0; i < robot_count; i++) {
                int id = robots[i].next[(dir * robots[i].count) + digits[i]];
                next_digits[i] = id;
                next_state += (unsigned long long)id * weights[i];
            }

            int next_g = node.g + 1;
            int old_g;

            if (state_map_get(&seen, next_state, &old_g) && next_g >= old_g)
                continue;

            state_map_set(&seen, next_state, next_g);
            heap_push(&heap,
                      (struct search_node){
                          next_state, next_g, next_g + broadcast_heuristic(robots, next_digits, robot_count)});
        }
    }

    DEBUG_LOG("Broadcast finishes in %d instructions\n", answer);

    da_free(heap);
    state_map_free(&seen);
    free(weights);
    free(digits);
    free(next_digits);
    robots_free(robots, robot_count);
    return answer;
}


int main(void)
{
    grid_list_t grids = grids_read(stdin);
    DEBUG_LOG("Read %zu grids\n", grids.count);

    unsigned long long part1 = 1;
    unsigned long long part2 = 1;

    for (size_t i = 0; i < grids.count; i++) {
        struct grid *grid = &grids.items[i];
        DEBUG_LOG("Grid %zu size (%ldx%ld)\n", i, grid->width, grid->height);

        step_list steps = solve_grid(grid);
        int total = 0;

        da_foreach(int, s, &steps)
        {
            total += *s;
        }

        part1 *= total;
        da_free(steps);

        int broadcast = solve_grid_broadcast(grid);

        part2 *= (unsigned long long)broadcast;
    }


    printf("Part 1: %llu\n", part1);
    printf("Part 2: %llu\n", part2);


    for (size_t i = 0; i < grids.count; i++) {
        free(grids.items[i].data);
    }

    da_free(grids);
    return EXIT_SUCCESS;
}
