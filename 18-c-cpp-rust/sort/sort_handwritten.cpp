// Test 2 in C++: the same hand-written quicksort as c/sort_inline.c and rs/src/bin/handwritten.rs
// (median-of-three pivot, insertion sort for short runs), instead of std::sort. Same generator and checksum.
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

static void insertion(std::uint32_t *a, long n) {
    for (long i = 1; i < n; i++) { std::uint32_t v = a[i]; long j = i - 1; while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; } a[j + 1] = v; }
}

static void quick(std::uint32_t *a, long n) {
    while (n > 24) {
        std::uint32_t x = a[0], y = a[n / 2], z = a[n - 1];
        std::uint32_t p = x < y ? (y < z ? y : (x < z ? z : x)) : (x < z ? x : (y < z ? z : y));
        long i = 0, j = n - 1;
        while (i <= j) { while (a[i] < p) i++; while (a[j] > p) j--; if (i <= j) { std::swap(a[i], a[j]); i++; j--; } }
        if (j + 1 < n - i) { quick(a, j + 1); a += i; n -= i; } else { quick(a + i, n - i); n = j + 1; }
    }
    insertion(a, n);
}

int main(int argc, char **argv) {
    std::size_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 10000000;
    std::vector<std::uint32_t> prices(n);
    std::uint64_t s = 42;   // xorshift64: prices from 0.01 to 99,999.99
    for (auto &p : prices) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; p = 1 + s % 9999999; }

    auto t0 = std::chrono::steady_clock::now();
    quick(prices.data(), (long)n);
    std::fprintf(stderr, "sort %.4f\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());

    std::uint64_t check = 0;
    for (auto p : prices) check = check * 31 + p;
    std::printf("cheapest %u, dearest %u, check %llu\n", prices.front(), prices.back(), (unsigned long long)check);
    return 0;
}
