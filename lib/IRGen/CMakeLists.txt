add_mlir_library(IgnisIRGen
  IRGen.cpp

  DEPENDS
  IgnisOpsIncGen

  LINK_LIBS PUBLIC
  IgnisDialect
  IgnisFrontend
  MLIRIR
  MLIRFuncDialect
  MLIRMemRefDialect
  )
