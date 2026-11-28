// Test 3's inline side: sort_inline.c with the same noipa attributes as sort_fnptr.c on quick() and insertion(),
// so the two builds differ only in how each comparison is made (a direct `<` here, a call through a function pointer there).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }

__attribute__((noipa)) static void insertion(uint32_t *a, long n) {
    for (long i = 1; i < n; i++) { uint32_t v = a[i]; long j = i - 1; while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; } a[j + 1] = v; }
}

__attribute__((noipa)) static void quick(uint32_t *a, long n) {
    while (n > 24) {
        uint32_t x = a[0], y = a[n / 2], z = a[n - 1];
        uint32_t p = x < y ? (y < z ? y : (x < z ? z : x)) : (x < z ? x : (y < z ? z : y));
        long i = 0, j = n - 1;
        while (i <= j) { while (a[i] < p) i++; while (a[j] > p) j--; if (i <= j) { uint32_t t = a[i]; a[i] = a[j]; a[j] = t; i++; j--; } }
        if (j + 1 < n - i) { quick(a, j + 1); a += i; n -= i; } else { quick(a + i, n - i); n = j + 1; }
    }
    insertion(a, n);
}

int main(int argc, char **argv) {
    size_t n = argc > 1 ? strtoull(argv[1], NULL, 10) : 10000000;
    uint32_t *prices = malloc(n * sizeof *prices);
    if (!prices) { perror("malloc"); return 1; }
    uint64_t s = 42;   // xorshift64: prices from 0.01 to 99,999.99
    for (size_t i = 0; i < n; i++) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; prices[i] = 1 + s % 9999999; }

    double t0 = now();
    quick(prices, (long)n);
    fprintf(stderr, "sort %.4f\n", now() - t0);

    uint64_t check = 0;
    for (size_t i = 0; i < n; i++) check = check * 31 + prices[i];
    printf("cheapest %u, dearest %u, check %llu\n", prices[0], prices[n - 1], (unsigned long long)check);
    free(prices);
    return 0;
}
