// RUN: ignis-opt %s --ignis-fold | FileCheck %s

// Constant arithmetic collapses to a single ignis.const.
// CHECK-LABEL: func.func @add_constants
func.func @add_constants() -> i64 {
  %0 = ignis.const 2 : i64
  %1 = ignis.const 3 : i64
  %2 = ignis.binary add %0, %1 : i64
  // CHECK: %[[C:.*]] = ignis.const 5 : i64
  // CHECK: ignis.return %[[C]] : i64
  ignis.return %2 : i64
}

// CHECK-LABEL: func.func @fold_compare
func.func @fold_compare() -> i1 {
  %0 = ignis.const 2 : i64
  %1 = ignis.const 3 : i64
  %2 = ignis.cmp lt %0, %1 : i64
  // CHECK: ignis.const true
  ignis.return %2 : i1
}

// CHECK-LABEL: func.func @fold_chain
func.func @fold_chain() -> i64 {
  %0 = ignis.const 4 : i64
  %1 = ignis.const 5 : i64
  %2 = ignis.binary mul %0, %1 : i64
  %3 = ignis.const 2 : i64
  %4 = ignis.binary sub %2, %3 : i64
  // CHECK: ignis.const 18 : i64
  ignis.return %4 : i64
}
