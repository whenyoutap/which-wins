// Sort 10 million prices (in cents), plain Rust: the standard library's sort_unstable.
// Same generator and checksum as the C and C++ versions.
fn main() {
    let n: usize = std::env::args().nth(1).and_then(|a| a.parse().ok()).unwrap_or(10_000_000);
    let mut s: u64 = 42; // xorshift64: prices from 0.01 to 99,999.99
    let mut prices: Vec<u32> = (0..n)
        .map(|_| {
            s ^= s << 13;
            s ^= s >> 7;
            s ^= s << 17;
            (1 + s % 9_999_999) as u32
        })
        .collect();

    let t0 = std::time::Instant::now();
    prices.sort_unstable();
    eprintln!("sort {:.4}", t0.elapsed().as_secs_f64());

    let check = prices.iter().fold(0u64, |c, &p| c.wrapping_mul(31).wrapping_add(p as u64));
    println!("cheapest {}, dearest {}, check {}", prices[0], prices[n - 1], check);
}
