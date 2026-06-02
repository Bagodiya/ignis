#include "ignis/Backend.h"

#include "mlir/ExecutionEngine/ExecutionEngine.h"
#include "mlir/ExecutionEngine/OptUtils.h"
#include "mlir/Target/LLVMIR/Dialect/Builtin/BuiltinToLLVMIRTranslation.h"
#include "mlir/Target/LLVMIR/Dialect/LLVMIR/LLVMToLLVMIRTranslation.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/raw_ostream.h"

#include <cstdint>
#include <cstdio>

extern "C" {
void ignis_print_int(int64_t value);
void ignis_print_float(double value);
void ignis_print_bool(int64_t value);
}

// The runtime is statically available to the JIT process through these symbols.
extern "C" void ignis_print_int(int64_t value) {
  std::printf("%lld\n", static_cast<long long>(value));
}
extern "C" void ignis_print_float(double value) { std::printf("%g\n", value); }
extern "C" void ignis_print_bool(int64_t value) {
  std::printf("%s\n", value ? "true" : "false");
}

namespace ignis {

int runJIT(mlir::ModuleOp module, bool optimize, bool &ok) {
  ok = true;
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();

  mlir::registerBuiltinDialectTranslation(*module.getContext());
  mlir::registerLLVMDialectTranslation(*module.getContext());

  auto optPipeline =
      mlir::makeOptimizingTransformer(optimize ? 2 : 0, /*sizeLevel=*/0,
                                      /*targetMachine=*/nullptr);

  mlir::ExecutionEngineOptions options;
  options.transformer = optPipeline;
  options.jitCodeGenOptLevel = optimize ? llvm::CodeGenOptLevel::Default
                                        : llvm::CodeGenOptLevel::None;

  auto maybeEngine = mlir::ExecutionEngine::create(module, options);
  if (!maybeEngine) {
    llvm::errs() << "failed to construct the JIT execution engine\n";
    ok = false;
    return 1;
  }
  auto &engine = maybeEngine.get();

  // Look up the raw address of main and call it directly. main has signature
  // () -> i64, so its symbol is an int64_t(*)() with no calling-convention
  // ambiguity (no need for an _mlir_ciface_ wrapper).
  auto maybeMain = engine->lookup("main");
  if (!maybeMain) {
    llvm::errs() << "JIT could not find main()\n";
    ok = false;
    return 1;
  }
  auto mainFn = reinterpret_cast<int64_t (*)()>(maybeMain.get());
  return static_cast<int>(mainFn());
}

} // namespace ignis
