llvm_map_components_to_libnames(IGNIS_LLVM_LIBS
  Core
  Support
  native
  CodeGen
  MC
  Target
  Passes
  ExecutionEngine
  OrcJIT)

add_mlir_library(IgnisBackend
  JIT.cpp
  AOT.cpp
  Translate.cpp

  LINK_LIBS PUBLIC
  IgnisDialect
  MLIRIR
  MLIRExecutionEngine
  MLIRTargetLLVMIRExport
  MLIRBuiltinToLLVMIRTranslation
  MLIRLLVMToLLVMIRTranslation
  ${IGNIS_LLVM_LIBS}
  )
