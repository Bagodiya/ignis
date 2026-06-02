#ifndef IGNIS_PASSES_H
#define IGNIS_PASSES_H

#include "mlir/Pass/Pass.h"
#include <memory>

namespace mlir {
namespace ignis {

std::unique_ptr<Pass> createIgnisFoldPass();
std::unique_ptr<Pass> createIgnisDCEPass();
std::unique_ptr<Pass> createLowerIgnisPass();

#define GEN_PASS_DECL
#include "ignis/Passes.h.inc"

#define GEN_PASS_REGISTRATION
#include "ignis/Passes.h.inc"

// Registers the --ignis-optimize pipeline (fold + DCE) and the full
// --ignis-to-llvm lowering pipeline.
void registerIgnisPipelines();

// Appends the upstream passes that take the standard dialects produced by
// LowerIgnis down to the LLVM dialect.
void buildLowerToLLVMPipeline(OpPassManager &pm);

} // namespace ignis
} // namespace mlir

#endif // IGNIS_PASSES_H
