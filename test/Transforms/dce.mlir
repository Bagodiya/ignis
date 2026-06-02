// RUN: ignis-opt %s --ignis-dce | FileCheck %s

// Pure ops with no uses are removed; the print (side-effecting) stays.
// CHECK-LABEL: func.func @dead_values
func.func @dead_values() -> i64 {
  %0 = ignis.const 7 : i64
  // CHECK-NOT: ignis.const 99
  %dead = ignis.const 99 : i64
  // CHECK-NOT: ignis.binary
  %unused = ignis.binary add %0, %0 : i64
  // CHECK: ignis.print
  ignis.print %0 : i64
  // CHECK: ignis.return
  ignis.return %0 : i64
}

// RUN: ignis-opt %s --ignis-optimize | FileCheck %s --check-prefix=OPT
// OPT-LABEL: func.func @fold_then_dce
func.func @fold_then_dce() -> i64 {
  %0 = ignis.const 2 : i64
  %1 = ignis.const 3 : i64
  %2 = ignis.binary add %0, %1 : i64
  // OPT: %[[C:.*]] = ignis.const 5 : i64
  // OPT-NEXT: ignis.print %[[C]]
  // OPT-NEXT: ignis.return %[[C]]
  ignis.print %2 : i64
  ignis.return %2 : i64
}
