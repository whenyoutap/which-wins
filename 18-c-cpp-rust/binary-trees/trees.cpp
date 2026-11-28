// binary-trees in plain modern C++ (the Computer Language Benchmarks Game task, single thread).
// Same steps as the C and Rust versions. One heap allocation per node (std::unique_ptr), children first.
#include <cstdio>
#include <cstdlib>
#include <memory>

struct Node { std::unique_ptr<Node> left, right; };

static std::unique_ptr<Node> make(int depth) {
    if (depth == 0) return std::make_unique<Node>();
    auto left = make(depth - 1);
    auto right = make(depth - 1);
    return std::unique_ptr<Node>(new Node{std::move(left), std::move(right)});
}

static long check(const Node &n) { return 1 + (n.left ? check(*n.left) + check(*n.right) : 0); }

int main(int argc, char **argv) {
    int min = 4, max = argc > 1 ? std::atoi(argv[1]) : 21;
    if (max < min + 2) max = min + 2;

    {
        auto stretch = make(max + 1);
        std::printf("stretch tree of depth %d\t check: %ld\n", max + 1, check(*stretch));
    }   // freed here

    auto long_lived = make(max);
    for (int d = min; d <= max; d += 2) {
        long iterations = 1L << (max - d + min), sum = 0;
        for (long i = 0; i < iterations; i++) { auto t = make(d); sum += check(*t); }
        std::printf("%ld\t trees of depth %d\t check: %ld\n", iterations, d, sum);
    }
    std::printf("long lived tree of depth %d\t check: %ld\n", max, check(*long_lived));
    return 0;
}
