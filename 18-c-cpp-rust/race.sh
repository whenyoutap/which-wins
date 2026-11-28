#!/bin/bash
# Race C, C++ and Rust (and Go on n-body) on one task, the way the reels did:
#   ./race.sh nbody          50,000,000 steps of a 5-planet simulation (floating-point maths)
#   ./race.sh binary-trees   build and free 1,398,096 binary trees, depth 20 (memory allocation)
#   ./race.sh sort           sort 10,000,000 prices; each program times only its sort (built-in sorts, the same hand-written quicksort
#                            in all three, and that quicksort in C with the compare called through a function pointer)
# Builds every version, checks they all print the same output, then runs ROUNDS rounds (default 15) in rotating order,
# each run pinned to one CPU core (CORE, default 2) with taskset, and prints the median, fastest and slowest time of each build.
# Needs: gcc, g++, cargo (rustup), and optionally clang/clang++ (with ld.lld for the LTO builds) and go.
# Leave the machine idle while it runs: other work changes the times, not usually the winner.
set -euo pipefail
cd "$(dirname "$0")"
TASK=${1:?usage: ./race.sh nbody|binary-trees|sort}; ROUNDS=${ROUNDS:-15}; CORE=${CORE:-2}
OUT=$PWD/out/$TASK; mkdir -p "$OUT"; declare -A CMD

case $TASK in
  nbody)
    ARG=${N:-50000000}; cd nbody
    gcc -O3 -o "$OUT/c-gcc" nbody.c -lm;                     CMD[c-gcc]="gcc -O3"
    g++ -O3 -std=c++20 -o "$OUT/cpp-gcc" nbody.cpp;          CMD[cpp-gcc]="g++ -O3 -std=c++20"
    gcc -O3 -march=native -o "$OUT/c-gcc-native" nbody.c -lm; CMD[c-gcc-native]="gcc -O3 -march=native"
    (cd rust && CARGO_TARGET_DIR="$OUT/target" cargo build --release -q) && cp "$OUT/target/release/nbody" "$OUT/rust"; CMD[rust]="cargo build --release"
    (cd rust && CARGO_TARGET_DIR="$OUT/target-native" RUSTFLAGS="-C target-cpu=native" cargo build --release -q) && cp "$OUT/target-native/release/nbody" "$OUT/rust-native"; CMD[rust-native]="RUSTFLAGS='-C target-cpu=native' cargo build --release"
    if command -v go > /dev/null; then (cd go && go build -o "$OUT/go" .); CMD[go]="go build"; fi
    if command -v clang > /dev/null; then clang -O3 -o "$OUT/c-clang" nbody.c -lm; CMD[c-clang]="clang -O3"; fi ;;
  binary-trees)
    ARG=${DEPTH:-20}; cd binary-trees
    gcc -O3 -o "$OUT/c-gcc" trees.c;                         CMD[c-gcc]="gcc -O3"
    g++ -O3 -o "$OUT/cpp-gcc" trees.cpp;                     CMD[cpp-gcc]="g++ -O3"
    gcc -O3 -march=native -flto -o "$OUT/c-gcc-fast" trees.c;    CMD[c-gcc-fast]="gcc -O3 -march=native -flto"
    g++ -O3 -march=native -flto -o "$OUT/cpp-gcc-fast" trees.cpp; CMD[cpp-gcc-fast]="g++ -O3 -march=native -flto"
    (cd rust && CARGO_TARGET_DIR="$OUT/target" cargo build --release -q) && cp "$OUT/target/release/trees" "$OUT/rust"; CMD[rust]="cargo build --release"
    (cd rust && CARGO_TARGET_DIR="$OUT/target-fast" RUSTFLAGS="-C target-cpu=native" cargo build --profile fast -q) && cp "$OUT/target-fast/fast/trees" "$OUT/rust-fast"; CMD[rust-fast]="RUSTFLAGS='-C target-cpu=native' cargo build --profile fast (fat LTO, 1 codegen unit, panic=abort)"
    if command -v clang > /dev/null; then
      clang -O3 -o "$OUT/c-clang" trees.c; CMD[c-clang]="clang -O3"; clang++ -O3 -o "$OUT/cpp-clang" trees.cpp; CMD[cpp-clang]="clang++ -O3"
      if command -v ld.lld > /dev/null; then
        clang -O3 -march=native -flto -fuse-ld=lld -o "$OUT/c-clang-fast" trees.c; CMD[c-clang-fast]="clang -O3 -march=native -flto -fuse-ld=lld"
        clang++ -O3 -march=native -flto -fuse-ld=lld -o "$OUT/cpp-clang-fast" trees.cpp; CMD[cpp-clang-fast]="clang++ -O3 -march=native -flto -fuse-ld=lld"
      fi
    fi ;;
  sort)
    ARG=${N:-10000000}; cd sort
    gcc -O3 -o "$OUT/c-qsort" sort.c;                         CMD[c-qsort]="gcc -O3, qsort()"
    gcc -O3 -o "$OUT/c-handwritten" sort_inline.c;            CMD[c-handwritten]="gcc -O3, hand-written quicksort"
    gcc -O3 -o "$OUT/c-handwritten-fnptr" sort_fnptr.c;       CMD[c-handwritten-fnptr]="gcc -O3, same quicksort, compare through a function pointer"
    gcc -O3 -o "$OUT/c-handwritten-noipa" sort_inline_noipa.c; CMD[c-handwritten-noipa]="gcc -O3, same quicksort, compare inline (same noipa attributes as the pointer build)"
    g++ -O3 -o "$OUT/cpp-std-sort" sort.cpp;                  CMD[cpp-std-sort]="g++ -O3, std::sort"
    g++ -O3 -o "$OUT/cpp-handwritten" sort_handwritten.cpp;   CMD[cpp-handwritten]="g++ -O3, hand-written quicksort"
    (cd rust && CARGO_TARGET_DIR="$OUT/target" cargo build --release -q --bins) && cp "$OUT/target/release/sort" "$OUT/rust-sort-unstable" && cp "$OUT/target/release/handwritten" "$OUT/rust-handwritten"
    CMD[rust-sort-unstable]="cargo build --release, sort_unstable()"; CMD[rust-handwritten]="cargo build --release, hand-written quicksort" ;;
  *) echo "unknown task: $TASK (nbody, binary-trees or sort)"; exit 1 ;;
esac

BUILDS=($(printf '%s\n' "${!CMD[@]}" | sort)); REF=$("$OUT/${BUILDS[0]}" "$ARG" 2>/dev/null | md5sum)
for b in "${BUILDS[@]}"; do [ "$("$OUT/$b" "$ARG" 2>/dev/null | md5sum)" == "$REF" ] || { echo "output differs: $b"; exit 1; }; done
echo "all ${#BUILDS[@]} builds print the same output:"; "$OUT/${BUILDS[0]}" "$ARG" 2>/dev/null | tail -2

: > "$OUT/times.tsv"; n=${#BUILDS[@]}
for k in $(seq 0 $((ROUNDS - 1))); do
  for j in $(seq 0 $((n - 1))); do b=${BUILDS[$(( (k + j) % n ))]}
    if [ "$TASK" = sort ]; then t=$(taskset -c "$CORE" "$OUT/$b" "$ARG" 2>&1 > /dev/null | awk '/^sort/ {print $2}')
    else s=$(date +%s.%N); taskset -c "$CORE" "$OUT/$b" "$ARG" > /dev/null; e=$(date +%s.%N); t=$(echo "$e - $s" | bc); fi
    printf '%s\t%s\n' "$b" "$t" >> "$OUT/times.tsv"
  done; printf '.'
done; echo

printf '%-15s %8s %8s %8s   %s\n' build median fastest slowest "how it was built"
for b in "${BUILDS[@]}"; do
  sort -n <(awk -v b="$b" '$1 == b { print $2 }' "$OUT/times.tsv") | awk -v b="$b" -v c="${CMD[$b]}" '{ t[NR] = $1 } END {
    m = (NR % 2) ? t[(NR + 1) / 2] : (t[NR / 2] + t[NR / 2 + 1]) / 2; printf "%-15s %7.3fs %7.3fs %7.3fs   %s\n", b, m, t[1], t[NR], c }'
done | sort -k2 -n
