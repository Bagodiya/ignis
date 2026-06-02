add_mlir_library(IgnisConversion
  LowerIgnis.cpp

  DEPENDS
  IgnisPassIncGen
  IgnisOpsIncGen

  LINK_LIBS PUBLIC
  IgnisDialect
  MLIRIR
  MLIRPass
  MLIRTransforms
  MLIRArithDialect
  MLIRSCFDialect
  MLIRControlFlowDialect
  MLIRFuncDialect
  MLIRMemRefDialect
  )
