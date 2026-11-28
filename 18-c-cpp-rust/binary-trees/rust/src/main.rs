// binary-trees in plain Rust (the Computer Language Benchmarks Game task, single thread).
// Same steps as the C and C++ versions. One heap allocation per node (Box), children first.
struct Node {
    left: Option<Box<Node>>,
    right: Option<Box<Node>>,
}

fn make(depth: u32) -> Box<Node> {
    if depth == 0 {
        return Box::new(Node { left: None, right: None });
    }
    let left = make(depth - 1);
    let right = make(depth - 1);
    Box::new(Node { left: Some(left), right: Some(right) })
}

fn check(n: &Node) -> i64 {
    1 + match (&n.left, &n.right) {
        (Some(l), Some(r)) => check(l) + check(r),
        _ => 0,
    }
}

fn main() {
    let min = 4;
    let max = std::env::args().nth(1).and_then(|a| a.parse().ok()).unwrap_or(21).max(min + 2);

    let stretch = make(max + 1);
    println!("stretch tree of depth {}\t check: {}", max + 1, check(&stretch));
    drop(stretch);

    let long_lived = make(max);
    for d in (min..=max).step_by(2) {
        let iterations: i64 = 1 << (max - d + min);
        let mut sum = 0;
        for _ in 0..iterations {
            let t = make(d);
            sum += check(&t);
        }
        println!("{}\t trees of depth {}\t check: {}", iterations, d, sum);
    }
    println!("long lived tree of depth {}\t check: {}", max, check(&long_lived));
}
