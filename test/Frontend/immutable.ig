// RUN: not ignis interp %s 2>&1 | FileCheck %s

// CHECK: error: cannot assign to immutable binding 'a'
fn main() -> int {
  let a = 1;
  a = 2;
  return a;
}
