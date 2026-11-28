// Counting builds (not timed in the race): the same programs with a counter in the compare function.
// Test 3: the same hand-written quicksort as sort_inline.c, but every comparison goes through a function pointer,
// the way qsort() calls your compare function. noipa stops GCC from seeing which function is passed and inlining it.
// So the only difference from sort_inline.c is how the comparison is called. Same generator and checksum.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

typedef int (*cmp_fn)(uint32_t, uint32_t);
static unsigned long long calls = 0;
static int by_price(uint32_t x, uint32_t y) { calls++; return (x > y) - (x < y); }

__attribute__((noipa)) static void insertion(uint32_t *a, long n, cmp_fn cmp) {
    for (long i = 1; i < n; i++) { uint32_t v = a[i]; long j = i - 1; while (j >= 0 && cmp(a[j], v) > 0) { a[j + 1] = a[j]; j--; } a[j + 1] = v; }
}

__attribute__((noipa)) static void quick(uint32_t *a, long n, cmp_fn cmp) {
    while (n > 24) {
        uint32_t x = a[0], y = a[n / 2], z = a[n - 1];
        uint32_t p = cmp(x, y) < 0 ? (cmp(y, z) < 0 ? y : (cmp(x, z) < 0 ? z : x)) : (cmp(x, z) < 0 ? x : (cmp(y, z) < 0 ? z : y));
        long i = 0, j = n - 1;
        while (i <= j) { while (cmp(a[i], p) < 0) i++; while (cmp(a[j], p) > 0) j--; if (i <= j) { uint32_t t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; } }
        if (j + 1 < n - i) { quick(a, j + 1, cmp); a += i; n -= i; } else { quick(a + i, n - i, cmp); n = j + 1; }
    }
    insertion(a, n, cmp);
}

int main(int argc, char **argv) {
    size_t n = argc > 1 ? strtoull(argv[1], NULL, 10) : 10000000;
    uint32_t *prices = malloc(n * sizeof *prices);
    if (!prices) { perror("malloc"); return 1; }
    uint64_t s = 42;   // xorshift64: prices from 0.01 to 99,999.99
    for (size_t i = 0; i < n; i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; prices[i] = 1 + s % 9999999; }

    double t0 = now();
    quick(prices, (long)n, by_price);
    fprintf(stderr, "sort %.4f calls %llu\n", now() - t0, calls);

    uint64_t check = 0;
    for (size_t i = 0; i < n; i++) check = check * 31 + prices[i];
    printf("cheapest %u, dearest %u, check %llu\n", prices[0], prices[n - 1], (unsigned long long)check);
    free(prices);
    return 0;
}
