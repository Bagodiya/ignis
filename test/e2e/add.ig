// RUN: ignis run %s | FileCheck %s
// RUN: ignis build %s -o %t && %t | FileCheck %s
// RUN: ignis interp %s | FileCheck %s

// CHECK: 5
fn main() -> int {
  let a = 2;
  let b = 3;
  let c = a + b;
  print(c);
  return c;
}
