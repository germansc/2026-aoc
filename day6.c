/*
 * Advent of Code 2026 - Day 6: Obscured Airfield
 */

#include "aoc.h"

#include <inttypes.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

/* The input's light IDs go up to 2026; arrays are indexed by ID. */
#define MAX_ID        5000
#define MAX_NEIGHBORS 4

/* Part 2 asks about this light after orienting the grid. */
#define PART2_QUERY_ID 2026


struct light {
    int32_t neighbors[MAX_NEIGHBORS];
    uint8_t nconnections;
};


void parse_light(char *line, struct light list[MAX_ID])
{
    char *conn = strstr(line, "-");
    ASSERT(conn != NULL, "invalid input '%s'", line);
    conn++;

    int32_t id;
    ASSERT(sscanf(line, "%" SCNd32 "-", &id) == 1, "invalid id '%s'", line);
    ASSERT(id >= 0 && id < MAX_ID, "light id %" PRId32 " is out of range", id);

    for (char *tok = strtok(conn, ", \r\n"); tok != NULL; tok = strtok(NULL, ", \r\n")) {
        int32_t neighbor;
        ASSERT(sscanf(tok, "%" SCNd32, &neighbor) == 1, "invalid target id '%s'", tok);
        ASSERT(neighbor >= 0 && neighbor < MAX_ID, "light id %" PRId32 " is out of range", neighbor);

        struct light *lhs = &list[id];
        struct light *rhs = &list[neighbor];

        lhs->neighbors[lhs->nconnections++] = neighbor;
        rhs->neighbors[rhs->nconnections++] = id;

        DEBUG_LOG("Registered connection %" PRId32 " -> %" PRId32 "\n", id, neighbor);
    }
}


int bfs_distances(int32_t start, struct light *list, int dist[MAX_ID])
{
    int32_t queue[MAX_ID];
    size_t head = 0;
    size_t tail = 0;
    int max_dist = 0;

    for (int32_t id = 0; id < MAX_ID; id++)
        dist[id] = -1;

    dist[start] = 0;
    queue[tail++] = start;

    while (head < tail) {
        int32_t cid = queue[head++];

        for (uint8_t i = 0; i < list[cid].nconnections; i++) {
            int32_t nid = list[cid].neighbors[i];

            if (dist[nid] != -1)
                continue;

            dist[nid] = dist[cid] + 1;
            if (dist[nid] > max_dist)
                max_dist = dist[nid];

            queue[tail++] = nid;
        }
    }

    return max_dist;
}


/* In a square grid the middle light is the one with the smallest eccentricity. */
int eccentricity(int32_t id, struct light *list)
{
    int dist[MAX_ID];

    return bfs_distances(id, list, dist);
}


void grid_coords(int32_t id, const int *dist_a, const int *dist_b, int dist_ab, int *x, int *y)
{
    int32_t nx = dist_a[id] - dist_b[id] + dist_ab;
    int32_t ny = dist_a[id] + dist_b[id] - dist_ab;

    ASSERT(nx % 2 == 0 && ny % 2 == 0, "non-integer grid coordinate for light %" PRId32, id);
    *x = (int)(nx / 2);
    *y = (int)(ny / 2);
}


void part2_coords(struct light *list, int32_t *answer_x, int32_t *answer_y)
{
    int32_t corners[4];
    size_t ncorners = 0;
    int dist_a[MAX_ID];
    int dist_b[MAX_ID];

    for (int32_t id = 0; id < MAX_ID; id++) {
        if (list[id].nconnections == 2) {
            corners[ncorners++] = id;
        }
    }
    ASSERT(ncorners == 4, "expected 4 corners, got %zu", ncorners);

    int32_t a = corners[0];
    bfs_distances(a, list, dist_a);

    int32_t c = corners[1];
    for (size_t i = 1; i < ncorners; i++) {
        if (dist_a[corners[i]] > dist_a[c]) {
            c = corners[i];
        }
    }

    int32_t b = -1;
    for (size_t i = 0; i < ncorners; i++) {
        if (corners[i] != a && corners[i] != c) {
            b = corners[i];
            break;
        }
    }
    ASSERT(b != -1, "could not find an adjacent corner");

    bfs_distances(b, list, dist_b);
    int dist_ab = dist_a[b];

    int s1x, s1y, s2x, s2y, s3x, s3y, qx, qy;
    grid_coords(1, dist_a, dist_b, dist_ab, &s1x, &s1y);
    grid_coords(2, dist_a, dist_b, dist_ab, &s2x, &s2y);
    grid_coords(3, dist_a, dist_b, dist_ab, &s3x, &s3y);
    grid_coords(PART2_QUERY_ID, dist_a, dist_b, dist_ab, &qx, &qy);

    int32_t ax = s2x - s1x;
    int32_t ay = s2y - s1y;
    int32_t bx = s3x - s1x;
    int32_t by = s3y - s1y;
    int32_t vx = qx - s1x;
    int32_t vy = qy - s1y;

    int32_t den = (ax * by) - (ay * bx);
    ASSERT(den != 0, "anchor lights are collinear");

    int32_t p = (vx * by) - (vy * bx);
    int32_t q = (ax * vy) - (ay * vx);

    const int32_t t1x = 47, t1y = 30;
    const int32_t t2x = 29, t2y = 59;
    const int32_t t3x = 56, t3y = 35;

    int32_t apx = t2x - t1x;
    int32_t apy = t2y - t1y;
    int32_t bpx = t3x - t1x;
    int32_t bpy = t3y - t1y;

    int32_t nx = (p * apx) + (q * bpx);
    int32_t ny = (p * apy) + (q * bpy);

    ASSERT(nx % den == 0 && ny % den == 0, "transformed coordinates are not integral");

    *answer_x = t1x + (nx / den);
    *answer_y = t1y + (ny / den);
}


int main(void)
{
    char *line = NULL;
    size_t cap = 0;
    ssize_t len;
    struct light list[MAX_ID] = {0};
    int32_t part1 = -1;
    int min_eccentricity = INT_MAX;

    while ((len = getline(&line, &cap, stdin)) != -1) {
        parse_light(line, list);
    }

    for (int32_t id = 0; id < MAX_ID; id++) {
        if (list[id].nconnections == 0)
            continue;

        int ecc = eccentricity(id, list);
        DEBUG_LOG("checking for center: %" PRId32 " (eccentricity %" PRId16 ")...\n", id, ecc);

        if (ecc < min_eccentricity) {
            min_eccentricity = ecc;
            part1 = id;
        }
    }

    printf("Part 1: %" PRId32 "\n", part1);

    if (list[PART2_QUERY_ID].nconnections == 0) {
        /* The part 1 sample uses different anchors and query ID. */
        printf("Part 2: n/a\n");
    } else {
        int32_t part2_x, part2_y;
        part2_coords(list, &part2_x, &part2_y);
        printf("Part 2: %" PRId32 ",%" PRId32 "\n", part2_x, part2_y);
    }

    free(line);
    return EXIT_SUCCESS;
}
