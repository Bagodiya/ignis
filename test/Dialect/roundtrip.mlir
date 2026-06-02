// RUN: ignis-opt %s | ignis-opt | FileCheck %s

// CHECK-LABEL: func.func @scalars
func.func @scalars() -> i64 {
  // CHECK: ignis.const 2 : i64
  %0 = ignis.const 2 : i64
  // CHECK: ignis.const 3 : i64
  %1 = ignis.const 3 : i64
  // CHECK: ignis.binary add %{{.*}}, %{{.*}} : i64
  %2 = ignis.binary add %0, %1 : i64
  // CHECK: ignis.neg %{{.*}} : i64
  %3 = ignis.neg %2 : i64
  // CHECK: ignis.print %{{.*}} : i64
  ignis.print %2 : i64
  // CHECK: ignis.return %{{.*}} : i64
  ignis.return %2 : i64
}

// CHECK-LABEL: func.func @compare
func.func @compare(%a: i64, %b: i64) -> i1 {
  // CHECK: ignis.cmp lt %{{.*}}, %{{.*}} : i64
  %0 = ignis.cmp lt %a, %b : i64
  // CHECK: ignis.not %{{.*}}
  %1 = ignis.not %0
  ignis.return %1 : i1
}

// CHECK-LABEL: func.func @control
func.func @control(%c: i1) {
  // CHECK: ignis.if %{{.*}} {
  ignis.if %c {
    ignis.yield
  // CHECK: } else {
  } else {
    ignis.yield
  }
  // CHECK: ignis.while {
  ignis.while {
    ignis.condition %c
  // CHECK: } do {
  } do {
    ignis.yield
  }
  ignis.return
}

// CHECK-LABEL: func.func @calls
func.func @calls(%x: i64) -> i64 {
  // CHECK: ignis.call @calls(%{{.*}}) : (i64) -> i64
  %0 = ignis.call @calls(%x) : (i64) -> i64
  ignis.return %0 : i64
}
