// RUN: not ignis interp %s 2>&1 | FileCheck %s

// CHECK: error: type mismatch in binary expression: int vs bool
fn main() -> int {
  let a = 1 + true;
  return a;
}
