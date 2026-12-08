#ifndef AOC_H
#define AOC_H

#include <stdlib.h>
#include <time.h>

/*
 * Small, dependency-free helpers shared by the day solutions.
 */

/* Number of elements in a fixed-size array. */
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

/* MIN/MAX/CLAMP evaluate their arguments more than once. */
#define MIN(a, b)        (((a) < (b)) ? (a) : (b))
#define MAX(a, b)        (((a) > (b)) ? (a) : (b))
#define CLAMP(x, lo, hi) (MIN(MAX((x), (lo)), (hi)))

/* Mark an intentionally unused parameter. */
#define UNUSED(x) ((void)(x))

/* Bit helpers for bit-mask puzzles. */
#define BIT(n)        (1ULL << (n))
#define HAS_BIT(x, n) (((x) & BIT(n)) != 0)

/* Row-major index into a flat width-by-height grid. */
#define IDX(x, y, w) ((y) * (w) + (x))

/* Swap two values of type T. */
#define SWAP(T, a, b)      \
    do {                   \
        T swap_tmp_ = (a); \
        (a) = (b);         \
        (b) = swap_tmp_;   \
    } while (0)


/* DEBUG_LOG(...) - printf-style message to stderr, only when compiled with "DEBUG" */
#ifdef DEBUG
#define DEBUG_LOG(...)                                                 \
    do {                                                               \
        fprintf(stderr, "[%s:%d @%s] ", __FILE__, __LINE__, __func__); \
        fprintf(stderr, __VA_ARGS__);                                  \
    } while (0)
#else
#define DEBUG_LOG(...)
#endif


/*
 * ASSERT(cond, ...) - report a failed condition and dies with an optional formatted message.
 */
#define ASSERT(cond, ...)                                              \
    do {                                                               \
        if (!(cond)) {                                                 \
            fprintf(stderr, "error: assertion '%s' failed!\n", #cond); \
            DIE(__VA_ARGS__);                                          \
        }                                                              \
    } while (0)


/*
 * DIE(...) - exit non-zero and prints an optional formatted message.
 */
#define DIE(...)                                                       \
    do {                                                               \
        fprintf(stderr, "[%s:%d @%s] ", __FILE__, __LINE__, __func__); \
        fprintf(stderr, "" __VA_ARGS__);                               \
        fprintf(stderr, "\n");                                         \
        exit(EXIT_FAILURE);                                            \
    } while (0)

/* Dynamic arrays */

#define DA_INIT_CAP 256

#define da_t(Type)       \
    struct {             \
        Type *items;     \
        size_t count;    \
        size_t capacity; \
    }

#define da_append(da, ...)                                                                     \
    do {                                                                                       \
        if ((da)->count >= (da)->capacity) {                                                   \
            (da)->capacity = (da)->capacity == 0 ? DA_INIT_CAP : (da)->capacity * 2;           \
            (da)->items = realloc((void *)(da)->items, (da)->capacity * sizeof(*(da)->items)); \
            ASSERT((da)->items != NULL, "out of memory");                                      \
        }                                                                                      \
        (da)->items[(da)->count++] = (__VA_ARGS__);                                            \
    } while (0)

#define da_free(da) free((void *)(da).items)

#define da_foreach(Type, it, da) for (Type *it = (da)->items; it < (da)->items + (da)->count; ++it)


/* Greatest common divisor (non-negative). */
static inline long long gcd(long long a, long long b)
{
    if (a < 0) {
        a = -a;
    }

    if (b < 0) {
        b = -b;
    }

    while (b != 0) {
        long long t = a % b;
        a = b;
        b = t;
    }

    return a;
}

/* Least common multiple; divides before multiplying to limit overflow. */
static inline long long lcm(long long a, long long b)
{
    long long g = gcd(a, b);
    return g == 0 ? 0 : (a / g) * b;
}

/* CPU time in seconds; wrap a part with (now_seconds() - start). */
static inline double now_seconds(void)
{
    return (double)clock() / (double)CLOCKS_PER_SEC;
}

#endif /* AOC_H */
