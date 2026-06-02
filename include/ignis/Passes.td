#ifndef IGNIS_PASSES_TD
#define IGNIS_PASSES_TD

include "mlir/Pass/PassBase.td"

def IgnisFold : Pass<"ignis-fold", "::mlir::func::FuncOp"> {
  let summary = "Constant-fold and canonicalize ignis operations.";
  let description = [{
    Applies the ignis dialect folders through the greedy pattern rewriter so
    that constant arithmetic collapses to a single ignis.const.
  }];
  let constructor = "::mlir::ignis::createIgnisFoldPass()";
  let dependentDialects = ["::mlir::ignis::IgnisDialect"];
}

def IgnisDCE : Pass<"ignis-dce", "::mlir::func::FuncOp"> {
  let summary = "Remove pure ignis operations that have no uses.";
  let description = [{
    Iterates to a fixpoint, erasing memory-effect-free operations whose results
    are all unused. Demonstrates authoring a transformation pass by hand.
  }];
  let constructor = "::mlir::ignis::createIgnisDCEPass()";
  let dependentDialects = ["::mlir::ignis::IgnisDialect"];
}

def LowerIgnis : Pass<"lower-ignis", "::mlir::ModuleOp"> {
  let summary = "Lower the ignis dialect to arith, scf, func and memref.";
  let constructor = "::mlir::ignis::createLowerIgnisPass()";
  let dependentDialects = [
    "::mlir::arith::ArithDialect",
    "::mlir::scf::SCFDialect",
    "::mlir::cf::ControlFlowDialect",
    "::mlir::func::FuncDialect",
    "::mlir::memref::MemRefDialect"
  ];
}

#endif // IGNIS_PASSES_TD
