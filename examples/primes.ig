// Counts the primes below a limit with a trial-division inner loop.
// A compute-heavy program used by the benchmark harness.
fn count_primes(limit: int) -> int {
  var count = 0;
  var n = 2;
  while n < limit {
    var d = 2;
    var isPrime = 1;
    while d * d <= n {
      if n % d == 0 {
        isPrime = 0;
      }
      d = d + 1;
    }
    if isPrime == 1 {
      count = count + 1;
    }
    n = n + 1;
  }
  return count;
}

fn main() -> int {
  let c = count_primes(50000);
  print(c);
  return 0;
}
