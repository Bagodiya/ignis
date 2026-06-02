// RUN: ignis-opt %s -split-input-file -verify-diagnostics

func.func @binary_type_mismatch(%a: i64, %b: f64) -> i64 {
  // expected-error @+1 {{requires the same type for all operands and results}}
  %0 = "ignis.binary"(%a, %b) {kind = 0 : i64} : (i64, f64) -> i64
  ignis.return %0 : i64
}

// -----

func.func @if_missing_yield(%c: i1) {
  // expected-error @+1 {{'then' region must end with ignis.yield}}
  "ignis.if"(%c) ({
    ignis.return
  }, {
  }) : (i1) -> ()
  ignis.return
}
