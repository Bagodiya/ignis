#include "ignis/Passes.h"

#include "mlir/Conversion/ArithToLLVM/ArithToLLVM.h"
#include "mlir/Conversion/ControlFlowToLLVM/ControlFlowToLLVM.h"
#include "mlir/Conversion/FuncToLLVM/ConvertFuncToLLVMPass.h"
#include "mlir/Conversion/MemRefToLLVM/MemRefToLLVM.h"
#include "mlir/Conversion/ReconcileUnrealizedCasts/ReconcileUnrealizedCasts.h"
#include "mlir/Conversion/SCFToControlFlow/SCFToControlFlow.h"
#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Pass/PassManager.h"
#include "mlir/Pass/PassRegistry.h"
#include "mlir/Transforms/Passes.h"

using namespace mlir;

void mlir::ignis::buildLowerToLLVMPipeline(OpPassManager &pm) {
  pm.addPass(createConvertSCFToCFPass());
  pm.addPass(createConvertControlFlowToLLVMPass());
  pm.addPass(createArithToLLVMConversionPass());
  pm.addPass(createConvertFuncToLLVMPass());
  pm.addPass(createFinalizeMemRefToLLVMConversionPass());
  pm.addPass(createReconcileUnrealizedCastsPass());
}

void mlir::ignis::registerIgnisPipelines() {
  PassPipelineRegistration<>(
      "ignis-optimize",
      "Constant-fold then eliminate dead code on the ignis dialect.",
      [](OpPassManager &pm) {
        pm.addNestedPass<func::FuncOp>(createIgnisFoldPass());
        pm.addNestedPass<func::FuncOp>(createIgnisDCEPass());
      });

  PassPipelineRegistration<>(
      "ignis-to-llvm",
      "Lower ignis all the way to the LLVM dialect.",
      [](OpPassManager &pm) {
        pm.addNestedPass<func::FuncOp>(createIgnisFoldPass());
        pm.addNestedPass<func::FuncOp>(createIgnisDCEPass());
        pm.addPass(createLowerIgnisPass());
        buildLowerToLLVMPipeline(pm);
      });
}
