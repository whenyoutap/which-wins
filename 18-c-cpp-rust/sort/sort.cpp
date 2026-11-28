// Sort 10 million prices (in cents), plain C++: std::sort from the standard library.
// Same generator and checksum as the C and Rust versions.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

int main(int argc, char **argv) {
    std::size_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 10000000;
    std::vector<std::uint32_t> prices(n);
    std::uint64_t s = 42;   // xorshift64: prices from 0.01 to 99,999.99
    for (auto &p : prices) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; p = 1 + s % 9999999; }

    auto t0 = std::chrono::steady_clock::now();
    std::sort(prices.begin(), prices.end());
    std::fprintf(stderr, "sort %.4f\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());

    std::uint64_t check = 0;
    for (auto p : prices) check = check * 31 + p;
    std::printf("cheapest %u, dearest %u, check %llu\n", prices.front(), prices.back(), (unsigned long long)check);
    return 0;
}
