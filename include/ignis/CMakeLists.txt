# Dialect, ops and enums.
set(LLVM_TARGET_DEFINITIONS IgnisOps.td)
mlir_tablegen(IgnisOps.h.inc -gen-op-decls)
mlir_tablegen(IgnisOps.cpp.inc -gen-op-defs)
mlir_tablegen(IgnisOpsDialect.h.inc -gen-dialect-decls -dialect=ignis)
mlir_tablegen(IgnisOpsDialect.cpp.inc -gen-dialect-defs -dialect=ignis)
mlir_tablegen(IgnisEnums.h.inc -gen-enum-decls)
mlir_tablegen(IgnisEnums.cpp.inc -gen-enum-defs)
add_public_tablegen_target(IgnisOpsIncGen)

# Passes.
set(LLVM_TARGET_DEFINITIONS Passes.td)
mlir_tablegen(Passes.h.inc -gen-pass-decls -name Ignis)
add_public_tablegen_target(IgnisPassIncGen)
