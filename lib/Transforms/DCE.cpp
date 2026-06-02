#include "ignis/IgnisOps.h"
#include "ignis/Passes.h"

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/IR/Operation.h"
#include "mlir/Interfaces/SideEffectInterfaces.h"
#include "llvm/ADT/SmallVector.h"

namespace mlir {
namespace ignis {
#define GEN_PASS_DEF_IGNISDCE
#include "ignis/Passes.h.inc"
} // namespace ignis
} // namespace mlir

using namespace mlir;
using namespace mlir::ignis;

namespace {
struct IgnisDCEPass : impl::IgnisDCEBase<IgnisDCEPass> {
  void runOnOperation() override {
    func::FuncOp func = getOperation();

    bool changed = true;
    while (changed) {
      changed = false;
      SmallVector<Operation *> toErase;
      // Walk post-order so a producer becomes dead once its consumers go.
      func.walk([&](Operation *op) {
        if (op->getNumResults() == 0)
          return;
        if (!isMemoryEffectFree(op))
          return;
        if (!op->use_empty())
          return;
        toErase.push_back(op);
      });
      for (Operation *op : toErase) {
        op->erase();
        changed = true;
      }
    }
  }
};
} // namespace

std::unique_ptr<Pass> mlir::ignis::createIgnisDCEPass() {
  return std::make_unique<IgnisDCEPass>();
}
