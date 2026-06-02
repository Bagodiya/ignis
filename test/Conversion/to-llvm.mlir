// RUN: ignis-opt %s --ignis-to-llvm | ignis-translate --mlir-to-llvmir | FileCheck %s

// CHECK: declare void @ignis_print_int(i64
func.func @main() -> i64 {
  %0 = ignis.const 2 : i64
  %1 = ignis.const 3 : i64
  %2 = ignis.binary add %0, %1 : i64
  ignis.print %2 : i64
  ignis.return %2 : i64
}

// CHECK-LABEL: define i64 @main()
// CHECK: call void @ignis_print_int(i64 5)
// CHECK: ret i64 5
