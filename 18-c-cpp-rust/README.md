# Which Wins? No. 18: C vs C++ vs Rust

**Same task, same laptop, plain code in each language. Which is fastest?**

The question we got most in the comments. Each task runs a plain, single-threaded program written the same way in every language,
built with the compiler most people use, then with every speed setting on. All builds must print the same output before any timing starts.

| Task | What it stresses | Default build winner | Every speed setting on |
|---|---|---|---|
| [n-body](nbody/) | Floating-point maths: 5 planets, 50,000,000 steps | Rust | Rust |
| [binary-trees](binary-trees/) | Memory: build and free 1,398,096 trees, one heap allocation per node | C | C |
| [sort](sort/) | Sort 10,000,000 prices with each language's own sort | Rust | Same hand-written quicksort: a tie |

## Run it yourself

```
./race.sh nbody
./race.sh binary-trees
./race.sh sort
```

Needs gcc, g++ and cargo. clang/clang++ (with `ld.lld` for the LTO builds) and Go are used when they are installed. The script builds every
version, checks they all print the same output, then runs 15 rounds in rotating order with each run pinned to one core, and prints the
median, fastest and slowest time per build. `ROUNDS=5 ./race.sh nbody` for a quicker run. Leave the machine idle while it runs.

## Our result

Intel Core i9-14900HX, Ubuntu 24.04 on WSL2, every run pinned to one core (`taskset -c 2`), 15 rounds, order rotated each round.
gcc/g++ 13.3, clang 23.1 (conda-forge), rustc 1.100.0, Go 1.27.4.

### n-body (26 Nov 2026), median of 15 runs

| Build | Time |
|---|---|
| Rust, `cargo build --release` | **1.385 s** |
| Rust, `target-cpu=native` | 1.384 s |
| C, `gcc -O3 -march=native` | 1.530 s |
| C, `gcc -O3` | 1.627 s |
| C++, `g++ -O3` | 1.639 s |
| Go, `go build` | 2.761 s |

Rust was faster than C and C++ in 15 of 15 rounds. A follow-up on 28 Nov with clang 23 for the C build: clang 1.74 s, gcc 1.69 s, Rust 1.40 s.

### binary-trees, depth 20 (28 Nov 2026), median of 15 runs

| Build | Default release build | Every speed setting on |
|---|---|---|
| C (gcc) | **2.97 s** | 3.04 s |
| Rust | 4.12 s | 3.67 s |
| C++ (g++) | 4.29 s | 4.26 s |
| C (clang) | 3.29 s | 3.31 s |
| C++ (clang++) | 4.36 s | 4.48 s |

"Every speed setting on" means `-O3 -march=native -flto` for C and C++, and fat LTO, one codegen unit, `panic=abort` and
`target-cpu=native` for Rust (the `fast` profile in `binary-trees/rust/Cargo.toml`). C was faster than Rust and C++ in 15 of 15 rounds.
The speed settings made Rust 11% faster (15 of 15) and did not clearly change C or C++. Peak memory was about 130 MB for every build.

One difference in the code: Rust's `check()` tests both child pointers, C and C++ test the left one and trust the right.
A Rust version that tests one pointer measured the same (median 4.36 s vs 4.33 s, faster in 3 of 9 interleaved rounds).

### sort, 10,000,000 prices (29 Nov 2026), median of 15 runs, timing only the sort

Three tests, each answering "was it the language?":

| Test | Build | Sort time |
|---|---|---|
| 1. Built-in sort | Rust, `sort_unstable()` | **0.135 s** |
| | C++, `std::sort` (g++ -O3) | 0.525 s |
| | C, `qsort()` (gcc -O3, glibc 2.39) | 1.015 s |
| 2. Same hand-written quicksort | C++ (`sort_handwritten.cpp`) | 0.588 s |
| | C (`sort_inline.c`) | 0.595 s |
| | Rust (`rust/src/bin/handwritten.rs`) | 0.602 s |
| 3. C, only the compare call changes | quicksort, compare inline (`sort_inline_noipa.c`) | 0.549 s |
| | same quicksort, compare through a function pointer (`sort_fnptr.c`) | 0.815 s |

- Test 1: Rust was faster than C++ and C in 15 of 15 rounds.
- Test 2: the three finished within 14 ms of each other by median; the head-to-heads split (Rust beat C in 7 of 15, C++ beat C in 10 of 15). Too close to call.
- Test 3: both builds carry the same `noipa` attributes on `quick()` and `insertion()`; the only difference is how each comparison is made
  (a direct `<`, or a three-way compare function called through a pointer, as `qsort()` does). Inline was faster in 15 of 15 (separate 15-round run, alternating order).
  The pointer version makes 283,719,008 compare calls; `qsort()` makes 220,102,601 (`count/` has the counting builds).

Rust's `sort_unstable` is based on ipnsort by Lukas Bergdoll and Orson Peters (Rust std docs); libstdc++'s `std::sort` is introsort.
With the same algorithm the three languages tied, so in this race most of the gap came from the sort each standard library ships.

## The rule

Neither language wins everything. On this laptop Rust won the maths task, plain C won the allocation task, and the sort was decided by each library's algorithm: the same hand-written sort tied. Change the task, the compiler,
or the allocator and the order can change: a pool allocator, for example, would remove most of the malloc and free work that decides
binary-trees. We did not test why each one wins.

## Want another task?

Open an issue with the task you want raced, or comment on the reel.
