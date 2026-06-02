add_llvm_executable(ignis ignis.cpp)
llvm_update_compile_flags(ignis)
# Export the driver's dynamic symbols so the ORC JIT can resolve the runtime
# functions (ignis_print_int/float/bool) that are linked into this executable.
set_target_properties(ignis PROPERTIES ENABLE_EXPORTS ON)
target_link_libraries(ignis PRIVATE
  IgnisFrontend
  IgnisDialect
  IgnisIRGen
  IgnisTransforms
  IgnisConversion
  IgnisBackend
  MLIRIR
  MLIRParser
  MLIRPass
  MLIRFuncDialect
  MLIRArithDialect
  MLIRSCFDialect
  MLIRControlFlowDialect
  MLIRMemRefDialect
  MLIRLLVMDialect)
mlir_check_all_link_libraries(ignis)
