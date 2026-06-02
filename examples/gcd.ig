fn gcd(a: int, b: int) -> int {
  var x = a;
  var y = b;
  while y != 0 {
    var t = y;
    y = x % y;
    x = t;
  }
  return x;
}

fn main() -> int {
  let g = gcd(1071, 462);
  print(g);
  return g;
}
