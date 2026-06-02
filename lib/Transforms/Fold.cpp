#include "ignis/IgnisOps.h"
#include "ignis/Passes.h"

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Transforms/GreedyPatternRewriteDriver.h"

namespace mlir {
namespace ignis {
#define GEN_PASS_DEF_IGNISFOLD
#include "ignis/Passes.h.inc"
} // namespace ignis
} // namespace mlir

using namespace mlir;
using namespace mlir::ignis;

namespace {
struct IgnisFoldPass : impl::IgnisFoldBase<IgnisFoldPass> {
  void runOnOperation() override {
    // The ignis ops define folders (hasFolder = 1); the greedy driver invokes
    // them and rematerializes folded results as ignis.const via the dialect's
    // ConstantLike op. An empty pattern set still drives folding to a fixpoint.
    RewritePatternSet patterns(&getContext());
    GreedyRewriteConfig config;
    if (failed(applyPatternsGreedily(getOperation(), std::move(patterns),
                                     config)))
      signalPassFailure();
  }
};
} // namespace

std::unique_ptr<Pass> mlir::ignis::createIgnisFoldPass() {
  return std::make_unique<IgnisFoldPass>();
}
