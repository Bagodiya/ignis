// Demonstrates float arithmetic and comparisons lowering to f64 / arith.*f.
fn average(a: float, b: float) -> float {
  return (a + b) / 2.0;
}

fn main() -> int {
  let x = 3.5;
  let y = 6.5;
  let m = average(x, y);
  print(m);
  if m > 4.0 {
    print(1);
  } else {
    print(0);
  }
  return 0;
}
