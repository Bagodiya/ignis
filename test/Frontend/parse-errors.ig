// RUN: not ignis interp %s 2>&1 | FileCheck %s

// CHECK: error: expected ';'
fn main() -> int {
  let a = 2
  return a;
}
