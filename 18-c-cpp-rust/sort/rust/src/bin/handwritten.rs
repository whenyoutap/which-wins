// The "why" test in Rust: the same hand-written quicksort as c/sort_inline.c (median-of-three pivot,
// insertion sort for short runs), instead of the standard library's sort_unstable. Same generator and checksum.
fn insertion(a: &mut [u32]) {
    for i in 1..a.len() {
        let v = a[i];
        let mut j = i;
        while j > 0 && a[j - 1] > v {
            a[j] = a[j - 1];
            j -= 1;
        }
        a[j] = v;
    }
}

fn quick(mut a: &mut [u32]) {
    while a.len() > 24 {
        let n = a.len();
        let (x, y, z) = (a[0], a[n / 2], a[n - 1]);
        let p = if x < y { if y < z { y } else if x < z { z } else { x } } else if x < z { x } else if y < z { z } else { y };
        let (mut i, mut j) = (0isize, n as isize - 1);
        while i <= j {
            while a[i as usize] < p { i += 1; }
            while a[j as usize] > p { j -= 1; }
            if i <= j { a.swap(i as usize, j as usize); i += 1; j -= 1; }
        }
        let (left, rest) = a.split_at_mut((j + 1) as usize);
        let right = &mut rest[(i - j - 1) as usize..];
        if left.len() < right.len() { quick(left); a = right; } else { quick(right); a = left; }
    }
    insertion(a);
}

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
    quick(&mut prices);
    eprintln!("sort {:.4}", t0.elapsed().as_secs_f64());

    let check = prices.iter().fold(0u64, |c, &p| c.wrapping_mul(31).wrapping_add(p as u64));
    println!("cheapest {}, dearest {}, check {}", prices[0], prices[n - 1], check);
}
