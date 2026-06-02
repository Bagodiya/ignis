// RUN: ignis run %s | FileCheck %s
// RUN: ignis build %s -o %t && %t | FileCheck %s
// RUN: ignis interp %s | FileCheck %s

// CHECK: 1
// CHECK-NEXT: 1
fn main() -> int {
  let x = 7;
  var r = 0;
  if x > 5 {
    r = 1;
  } else {
    r = 2;
  }
  print(r);

  let a = true;
  let b = false;
  if a && !b {
    print(1);
  } else {
    print(0);
  }
  return r;
}
