// RUN: ignis run %s | FileCheck %s
// RUN: ignis build %s -o %t && %t | FileCheck %s
// RUN: ignis interp %s | FileCheck %s

// CHECK: 55
fn fib(n: int) -> int {
  var a = 0;
  var b = 1;
  var i = 0;
  while i < n {
    var t = a + b;
    a = b;
    b = t;
    i = i + 1;
  }
  return a;
}

fn main() -> int {
  let r = fib(10);
  print(r);
  return r;
}
