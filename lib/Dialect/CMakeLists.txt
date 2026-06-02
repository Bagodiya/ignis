add_mlir_library(IgnisDialect
  IgnisDialect.cpp
  IgnisOps.cpp

  DEPENDS
  IgnisOpsIncGen

  LINK_LIBS PUBLIC
  MLIRIR
  MLIRSupport
  MLIRCallInterfaces
  MLIRControlFlowInterfaces
  MLIRInferTypeOpInterface
  MLIRSideEffectInterfaces
  )
