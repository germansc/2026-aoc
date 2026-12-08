/*
 * Advent of Code 2026 - Day 7: Lava Flows
 */

#include "aoc.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


struct location {
    char name[20];
    int found;
    int x;
    int y;
};


typedef da_t(struct location) da_location_t;
typedef da_t(char *) da_lines_t;

enum instruction_kind {
    INSTRUCTION_AT,
    INSTRUCTION_FROM,
    INSTRUCTION_BETWEEN,
};

struct instruction {
    char name[20];
    enum instruction_kind kind;
    int dx;
    int dy;
    char lhs[20];
    char rhs[20];
};

typedef da_t(struct instruction) da_instruction_t;
typedef da_t(char *) da_names_t;


static struct location *find_location(da_location_t *known, const char *name)
{
    da_foreach(struct location, it, known)
    {
        if (strcmp(it->name, name) == 0)
            return it;
    }

    return NULL;
}

static struct location parse_location(const char *name, da_lines_t *line_list, da_location_t *known);

/* Parse one "X is ..." instruction, recursively resolving whatever it depends on. */
static struct location parse_line(char *line, da_lines_t *line_list, da_location_t *known)
{
    char name[20] = {0};
    char lhs[20] = {0};
    char rhs[20] = {0};
    int x;
    int y;
    struct location loc = {0};

    if (sscanf(line, "%19s is at %d,%d", name, &x, &y) == 3) {
        loc.x = x;
        loc.y = y;
    } else if (sscanf(line, "%19s is between %19s and %19s", name, lhs, rhs) == 3) {
        struct location a = parse_location(lhs, line_list, known);
        struct location b = parse_location(rhs, line_list, known);

        ASSERT(((a.x + b.x) % 2 == 0) && ((a.y + b.y) % 2 == 0), "'%s' is not at integer coordinates", name);
        loc.x = (a.x + b.x) / 2;
        loc.y = (a.y + b.y) / 2;
    } else {
        int dx;
        int dy;

        ASSERT(sscanf(line, "%19s is %d,%d from %19s", name, &dx, &dy, lhs) == 4, "invalid instruction: '%s'", line);

        struct location ref = parse_location(lhs, line_list, known);
        loc.x = ref.x + dx;
        loc.y = ref.y + dy;
    }

    snprintf(loc.name, sizeof(loc.name), "%s", name);
    loc.found = 2;
    return loc;
}


static void parse_instruction(char *line, da_instruction_t *instructions)
{
    struct instruction instr = {0};
    char name[20] = {0};
    char lhs[20] = {0};
    char rhs[20] = {0};
    int x;
    int y;

    if (sscanf(line, "%19s is at %d,%d", name, &x, &y) == 3) {
        instr.kind = INSTRUCTION_AT;
        instr.dx = x;
        instr.dy = y;
    } else if (sscanf(line, "%19s is between %19s and %19s", name, lhs, rhs) == 3) {
        instr.kind = INSTRUCTION_BETWEEN;
    } else {
        ASSERT(sscanf(line, "%19s is %d,%d from %19s", name, &instr.dx, &instr.dy, lhs) == 4,
               "invalid instruction: '%s'",
               line);
        instr.kind = INSTRUCTION_FROM;
    }

    snprintf(instr.name, sizeof(instr.name), "%s", name);
    snprintf(instr.lhs, sizeof(instr.lhs), "%s", lhs);
    snprintf(instr.rhs, sizeof(instr.rhs), "%s", rhs);
    da_append(instructions, instr);
}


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

static struct location parse_location(const char *name, da_lines_t *line_list, da_location_t *known)
{
    struct location *cached = find_location(known, name);
    if (cached != NULL) {
        ASSERT(cached->found == 2, "cycle detected while resolving '%s'", name);
        return *cached;
    }

    struct location phold = {0};
    snprintf(phold.name, sizeof(phold.name), "%s", name);
    phold.found = 1;
    da_append(known, phold);

    da_foreach(char *, line, line_list)
    {
        char line_name[20] = {0};
        if (sscanf(*line, "%19s", line_name) != 1)
            continue;
        if (strcmp(line_name, name) != 0)
            continue;

        struct location resolved = parse_line(*line, line_list, known);

        /* da_append() may have moved the array while resolving, so look up again. */
        struct location *slot = find_location(known, name);
        ASSERT(slot != NULL, "lost location '%s' while resolving", name);
        *slot = resolved;
        return resolved;
    }

    DIE("no instruction defines location '%s'", name);
    return (struct location){0};
}


static int name_index(da_names_t *names, const char *name)
{
    for (size_t i = 0; i < names->count; i++) {
        if (strcmp(names->items[i], name) == 0)
            return (int)i;
    }

    return -1;
}

static int add_name(da_names_t *names, const char *name)
{
    int idx = name_index(names, name);
    if (idx >= 0)
        return idx;

    char *copy = malloc(strlen(name) + 1);
    ASSERT(copy != NULL, "out of memory");
    memcpy(copy, name, strlen(name) + 1);
    da_append(names, copy);
    return (int)names->count - 1;
}

static void collect_component(da_instruction_t *instructions, da_names_t *component)
{
    add_name(component, "X");

    for (size_t i = 0; i < component->count; i++) {
        const char *current = component->items[i];

        da_foreach(struct instruction, instr, instructions)
        {
            if (strcmp(instr->name, current) != 0 && strcmp(instr->lhs, current) != 0 &&
                strcmp(instr->rhs, current) != 0)
                continue;

            add_name(component, instr->name);
            if (instr->lhs[0] != '\0')
                add_name(component, instr->lhs);
            if (instr->rhs[0] != '\0')
                add_name(component, instr->rhs);
        }
    }
}

static double dabs(double v)
{
    return v < 0.0 ? -v : v;
}

/*
 * Part 2 is a linear system: each location has two unknowns, and every
 * instruction is one equation (x first, y second)... Gauss Jordan
 */
static void solve_part2(da_instruction_t *instructions)
{
    int x_defined = 0;

    da_foreach(struct instruction, instr, instructions)
    {
        if (strcmp(instr->name, "X") == 0) {
            x_defined = 1;
            break;
        }
    }

    if (!x_defined) {
        printf("Part 2: n/a\n");
        return;
    }

    da_names_t component = {0};
    collect_component(instructions, &component);

    size_t nvars = component.count;
    size_t nrows = 0;

    da_foreach(struct instruction, instr, instructions)
    {
        if (name_index(&component, instr->name) >= 0)
            nrows++;
    }

    ASSERT(nrows > 0, "no instructions for X");
    size_t stride = nvars + 2;
    double (*matrix)[stride] = calloc(nrows, sizeof(*matrix));
    ASSERT(matrix != NULL, "out of memory");

    size_t row = 0;
    da_foreach(struct instruction, instr, instructions)
    {
        int ni = name_index(&component, instr->name);
        if (ni < 0)
            continue;

        switch (instr->kind) {
        case INSTRUCTION_AT:
            matrix[row][ni] = 1.0;
            matrix[row][nvars] = (double)instr->dx;
            matrix[row][nvars + 1] = (double)instr->dy;
            break;
        case INSTRUCTION_FROM: {
            int li = name_index(&component, instr->lhs);
            ASSERT(li >= 0, "unknown location '%s'", instr->lhs);
            matrix[row][ni] = 1.0;
            matrix[row][li] -= 1.0;
            matrix[row][nvars] = (double)instr->dx;
            matrix[row][nvars + 1] = (double)instr->dy;
            break;
        }
        case INSTRUCTION_BETWEEN: {
            int li = name_index(&component, instr->lhs);
            int ri = name_index(&component, instr->rhs);
            ASSERT(li >= 0 && ri >= 0, "unknown locations in '%s'", instr->name);
            matrix[row][ni] = 2.0;
            matrix[row][li] -= 1.0;
            matrix[row][ri] -= 1.0;
            break;
        }
        }

        row++;
    }

    int *pivot = malloc(nrows * sizeof(int));
    ASSERT(pivot != NULL, "out of memory");

    size_t rank = 0;
    for (size_t col = 0; col < nvars && rank < nrows; col++) {
        size_t best_row = rank;
        double best = dabs(matrix[rank][col]);

        for (size_t r = rank + 1; r < nrows; r++) {
            double v = dabs(matrix[r][col]);
            if (v > best) {
                best = v;
                best_row = r;
            }
        }

        if (best < 1e-9)
            continue;

        if (best_row != rank) {
            for (size_t c = 0; c < stride; c++) {
                double tmp = matrix[rank][c];
                matrix[rank][c] = matrix[best_row][c];
                matrix[best_row][c] = tmp;
            }
        }

        double div = matrix[rank][col];
        for (size_t c = col; c < stride; c++)
            matrix[rank][c] /= div;

        for (size_t r = 0; r < nrows; r++) {
            if (r == rank)
                continue;

            double factor = matrix[r][col];
            if (dabs(factor) < 1e-12)
                continue;

            for (size_t c = col; c < stride; c++)
                matrix[r][c] -= factor * matrix[rank][c];
        }

        pivot[rank] = (int)col;
        rank++;
    }

    for (size_t r = rank; r < nrows; r++) {
        int zero = 1;
        for (size_t c = 0; c < nvars; c++) {
            if (dabs(matrix[r][c]) > 1e-7) {
                zero = 0;
                break;
            }
        }

        if (zero) {
            ASSERT(dabs(matrix[r][nvars]) < 1e-5 && dabs(matrix[r][nvars + 1]) < 1e-5, "inconsistent instructions");
        }
    }

    int target = name_index(&component, "X");
    ASSERT(target >= 0, "X is not defined");

    int target_row = -1;
    for (size_t r = 0; r < rank; r++) {
        if (pivot[r] == target) {
            target_row = (int)r;
            break;
        }
    }
    ASSERT(target_row >= 0, "X could not be determined");

    for (size_t c = 0; c < nvars; c++) {
        if ((int)c != target)
            ASSERT(dabs(matrix[(size_t)target_row][c]) < 1e-7, "X is not uniquely determined");
    }

    double sol_x = matrix[(size_t)target_row][nvars];
    double sol_y = matrix[(size_t)target_row][nvars + 1];

    long long x = (long long)(sol_x + (sol_x < 0 ? -0.5 : 0.5));
    long long y = (long long)(sol_y + (sol_y < 0 ? -0.5 : 0.5));

    ASSERT(dabs(sol_x - (double)x) < 1e-6, "X coordinate is not integral");
    ASSERT(dabs(sol_y - (double)y) < 1e-6, "Y coordinate is not integral");

    printf("Part 2: %lld,%lld\n", x, y);

    free(pivot);
    free(matrix);
    for (size_t i = 0; i < component.count; i++)
        free(component.items[i]);
    da_free(component);
}


int main(void)
{
    size_t len;
    da_lines_t line_list = {0};
    da_instruction_t instructions = {0};
    da_location_t known = {0};

    char *buf = read_all(stdin, &len);
    for (char *line = strtok(buf, "\n"); line != NULL; line = strtok(NULL, "\n")) {
        da_append(&line_list, line);
        parse_instruction(line, &instructions);
    }

    struct location shovel = parse_location("SHOVEL", &line_list, &known);
    printf("Part 1: %d,%d\n", shovel.x, shovel.y);

    solve_part2(&instructions);

    da_free(known);
    da_free(instructions);
    da_free(line_list);
    free(buf);
    return EXIT_SUCCESS;
}
