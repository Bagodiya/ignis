fn fib(n: int) -> int {
  var result = 0;
  if n < 2 {
    result = n;
  } else {
    result = fib(n - 1) + fib(n - 2);
  }
  return result;
}

fn main() -> int {
  let r = fib(20);
  print(r);
  return r;
}
