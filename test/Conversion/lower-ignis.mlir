// RUN: ignis-opt %s --lower-ignis | FileCheck %s

// CHECK-LABEL: func.func @arithmetic
func.func @arithmetic() -> i64 {
  %0 = ignis.const 2 : i64
  %1 = ignis.const 3 : i64
  %2 = ignis.binary add %0, %1 : i64
  // CHECK: arith.constant 2 : i64
  // CHECK: arith.constant 3 : i64
  // CHECK: arith.addi
  // CHECK: func.call @ignis_print_int
  ignis.print %2 : i64
  // CHECK: func.return
  ignis.return %2 : i64
}

// CHECK-LABEL: func.func @compare
func.func @compare(%a: i64, %b: i64) -> i1 {
  %0 = ignis.cmp lt %a, %b : i64
  // CHECK: arith.cmpi slt
  ignis.return %0 : i1
}

// CHECK-LABEL: func.func @loop
func.func @loop(%c: i1) {
  // CHECK: scf.while
  ignis.while {
    ignis.condition %c
  } do {
    // CHECK: scf.yield
    ignis.yield
  }
  ignis.return
}
