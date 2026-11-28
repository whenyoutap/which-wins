// binary-trees in plain C (the Computer Language Benchmarks Game task, single thread).
// Build many small perfect binary trees, count their nodes, free them. One malloc per node, children first.
#include <stdio.h>
#include <stdlib.h>

typedef struct Node { struct Node *left, *right; } Node;

static Node *make(int depth) {
    Node *left = NULL, *right = NULL;
    if (depth > 0) { left = make(depth - 1); right = make(depth - 1); }
    Node *n = malloc(sizeof *n);
    if (!n) { perror("malloc"); exit(1); }
    n->left = left; n->right = right;
    return n;
}

static long check(const Node *n) { return 1 + (n->left ? check(n->left) + check(n->right) : 0); }

static void release(Node *n) {
    if (n->left) { release(n->left); release(n->right); }
    free(n);
}

int main(int argc, char **argv) {
    int min = 4, max = argc > 1 ? atoi(argv[1]) : 21;
    if (max < min + 2) max = min + 2;

    Node *stretch = make(max + 1);
    printf("stretch tree of depth %d\t check: %ld\n", max + 1, check(stretch));
    release(stretch);

    Node *long_lived = make(max);
    for (int d = min; d <= max; d += 2) {
        long iterations = 1L << (max - d + min), sum = 0;
        for (long i = 0; i < iterations; i++) { Node *t = make(d); sum += check(t); release(t); }
        printf("%ld\t trees of depth %d\t check: %ld\n", iterations, d, sum);
    }
    printf("long lived tree of depth %d\t check: %ld\n", max, check(long_lived));
    release(long_lived);
    return 0;
}
