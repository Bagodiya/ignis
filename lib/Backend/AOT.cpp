#include "ignis/Backend.h"

#include "llvm/Analysis/TargetTransformInfo.h"
#include "llvm/IR/LegacyPassManager.h"
#include "llvm/MC/TargetRegistry.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Support/CodeGen.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/TargetSelect.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Target/TargetMachine.h"
#include "llvm/TargetParser/Host.h"

#include <cstdlib>

namespace ignis {

static llvm::TargetMachine *createHostTargetMachine(llvm::Module &module) {
  llvm::InitializeNativeTarget();
  llvm::InitializeNativeTargetAsmPrinter();

  std::string triple = llvm::sys::getDefaultTargetTriple();
  module.setTargetTriple(triple);

  std::string error;
  const llvm::Target *target =
      llvm::TargetRegistry::lookupTarget(triple, error);
  if (!target) {
    llvm::errs() << "failed to look up target: " << error << "\n";
    return nullptr;
  }

  llvm::TargetOptions options;
  return target->createTargetMachine(triple, "generic", "", options,
                                     llvm::Reloc::PIC_);
}

static void runLLVMOptPipeline(llvm::Module &module,
                               llvm::TargetMachine *machine, bool optimize) {
  llvm::PassBuilder pb(machine);
  llvm::LoopAnalysisManager lam;
  llvm::FunctionAnalysisManager fam;
  llvm::CGSCCAnalysisManager cgam;
  llvm::ModuleAnalysisManager mam;
  pb.registerModuleAnalyses(mam);
  pb.registerCGSCCAnalyses(cgam);
  pb.registerFunctionAnalyses(fam);
  pb.registerLoopAnalyses(lam);
  pb.crossRegisterProxies(lam, fam, cgam, mam);

  llvm::ModulePassManager mpm = pb.buildPerModuleDefaultPipeline(
      optimize ? llvm::OptimizationLevel::O2 : llvm::OptimizationLevel::O0);
  mpm.run(module, mam);
}

bool emitObjectFile(mlir::ModuleOp module, const std::string &objectPath,
                    bool optimize) {
  llvm::LLVMContext llvmContext;
  auto llvmModule = translateToLLVMIR(module, llvmContext);
  if (!llvmModule) {
    llvm::errs() << "failed to translate module to LLVM IR\n";
    return false;
  }

  llvm::TargetMachine *machine = createHostTargetMachine(*llvmModule);
  if (!machine)
    return false;
  llvmModule->setDataLayout(machine->createDataLayout());

  runLLVMOptPipeline(*llvmModule, machine, optimize);

  std::error_code ec;
  llvm::raw_fd_ostream dest(objectPath, ec, llvm::sys::fs::OF_None);
  if (ec) {
    llvm::errs() << "could not open " << objectPath << ": " << ec.message()
                 << "\n";
    return false;
  }

  llvm::legacy::PassManager pass;
  if (machine->addPassesToEmitFile(pass, dest, nullptr,
                                   llvm::CodeGenFileType::ObjectFile)) {
    llvm::errs() << "target machine cannot emit an object file\n";
    return false;
  }
  pass.run(*llvmModule);
  dest.flush();
  return true;
}

bool buildExecutable(mlir::ModuleOp module, const std::string &outputPath,
                     const std::string &runtimeSource, bool optimize) {
  std::string objectPath = outputPath + ".o";
  if (!emitObjectFile(module, objectPath, optimize))
    return false;

  // Link the program object with the freshly compiled runtime using clang.
  std::string cmd = "clang \"" + objectPath + "\" \"" + runtimeSource +
                    "\" -o \"" + outputPath + "\"";
  int rc = std::system(cmd.c_str());
  llvm::sys::fs::remove(objectPath);
  if (rc != 0) {
    llvm::errs() << "linking failed (command: " << cmd << ")\n";
    return false;
  }
  return true;
}

} // namespace ignis
