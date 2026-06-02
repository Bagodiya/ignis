#ifndef IGNIS_BACKEND_H
#define IGNIS_BACKEND_H

#include "mlir/IR/BuiltinOps.h"
#include "llvm/IR/Module.h"
#include <memory>
#include <string>

namespace llvm {
class LLVMContext;
} // namespace llvm

namespace ignis {

// Translates an LLVM-dialect MLIR module to an llvm::Module.
std::unique_ptr<llvm::Module>
translateToLLVMIR(mlir::ModuleOp module, llvm::LLVMContext &llvmContext);

// JIT-compiles and runs main(); returns its int result (used as exit code).
// On error, sets ok to false.
int runJIT(mlir::ModuleOp module, bool optimize, bool &ok);

// Emits a native object file for the LLVM-dialect module at objectPath.
bool emitObjectFile(mlir::ModuleOp module, const std::string &objectPath,
                    bool optimize);

// Emits an object then links it with the runtime into an executable using the
// system C compiler. runtimeSource is the path to ignis_runtime.c (compiled on
// the fly) so the produced binary is self-contained.
bool buildExecutable(mlir::ModuleOp module, const std::string &outputPath,
                     const std::string &runtimeSource, bool optimize);

} // namespace ignis

#endif // IGNIS_BACKEND_H
