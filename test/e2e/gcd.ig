// RUN: ignis run %s | FileCheck %s
// RUN: ignis build %s -o %t && %t | FileCheck %s
// RUN: ignis interp %s | FileCheck %s

// CHECK: 12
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
  let g = gcd(48, 36);
  print(g);
  return g;
}
