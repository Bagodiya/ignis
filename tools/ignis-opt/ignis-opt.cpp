#include "ignis/IgnisDialect.h"
#include "ignis/IgnisOps.h"
#include "ignis/Passes.h"

#include "mlir/Dialect/Arith/IR/Arith.h"
#include "mlir/Dialect/ControlFlow/IR/ControlFlow.h"
#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Dialect/LLVMIR/LLVMDialect.h"
#include "mlir/Dialect/MemRef/IR/MemRef.h"
#include "mlir/Dialect/SCF/IR/SCF.h"
#include "mlir/IR/DialectRegistry.h"
#include "mlir/InitAllPasses.h"
#include "mlir/Tools/mlir-opt/MlirOptMain.h"

using namespace mlir;

int main(int argc, char **argv) {
  DialectRegistry registry;
  registry.insert<ignis::IgnisDialect, func::FuncDialect, arith::ArithDialect,
                  scf::SCFDialect, cf::ControlFlowDialect,
                  memref::MemRefDialect, LLVM::LLVMDialect>();

  // The ignis passes plus the standard cleanup passes (canonicalize, cse, ...).
  registerAllPasses();
  ignis::registerIgnisPasses();
  ignis::registerIgnisPipelines();

  return asMainReturnCode(
      MlirOptMain(argc, argv, "ignis optimizer driver\n", registry));
}
