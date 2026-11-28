// Counting builds (not timed in the race): the same programs with a counter in the compare function.
// Sort 10 million prices (in cents), plain C: the standard library's qsort with a comparison function.
// Prices come from the same tiny random generator in all three languages, so all three sort the same numbers.
// Prints a checksum of the sorted order so the outputs can be compared, and the sort's own time (stderr).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

static unsigned long long calls = 0;
static int by_price(const void *a, const void *b) {
    calls++;
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv) {
    size_t n = argc > 1 ? strtoull(argv[1], NULL, 10) : 10000000;
    uint32_t *prices = malloc(n * sizeof *prices);
    if (!prices) { perror("malloc"); return 1; }
    uint64_t s = 42;   // xorshift64: prices from 0.01 to 99,999.99
    for (size_t i = 0; i < n; i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; prices[i] = 1 + s % 9999999; }

    double t0 = now();
    qsort(prices, n, sizeof *prices, by_price);
    fprintf(stderr, "sort %.4f calls %llu\n", now() - t0, calls);

    uint64_t check = 0;
    for (size_t i = 0; i < n; i++) check = check * 31 + prices[i];
    printf("cheapest %u, dearest %u, check %llu\n", prices[0], prices[n - 1], (unsigned long long)check);
    free(prices);
    return 0;
}
