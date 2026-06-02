add_mlir_library(IgnisTransforms
  Fold.cpp
  DCE.cpp
  Passes.cpp

  DEPENDS
  IgnisPassIncGen
  IgnisOpsIncGen

  LINK_LIBS PUBLIC
  IgnisDialect
  MLIRIR
  MLIRPass
  MLIRTransforms
  MLIRFuncDialect
  MLIRSCFToControlFlow
  MLIRControlFlowToLLVM
  MLIRArithToLLVM
  MLIRFuncToLLVM
  MLIRMemRefToLLVM
  MLIRReconcileUnrealizedCasts
  )
