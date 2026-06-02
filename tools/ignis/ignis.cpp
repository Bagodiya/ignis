#include "ignis/Backend.h"
#include "ignis/IRGen.h"
#include "ignis/IgnisDialect.h"
#include "ignis/IgnisOps.h"
#include "ignis/Interpreter.h"
#include "ignis/Parser.h"
#include "ignis/Passes.h"
#include "ignis/Sema.h"

#include "mlir/Dialect/Arith/IR/Arith.h"
#include "mlir/Dialect/ControlFlow/IR/ControlFlow.h"
#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Dialect/LLVMIR/LLVMDialect.h"
#include "mlir/Dialect/MemRef/IR/MemRef.h"
#include "mlir/Dialect/SCF/IR/SCF.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/Pass/PassManager.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/Support/raw_ostream.h"

#include <fstream>
#include <sstream>
#include <string>

using namespace mlir;

namespace {

const char *kRuntimeSource = R"RT(
#include <stdint.h>
#include <stdio.h>
void ignis_print_int(int64_t value) { printf("%lld\n", (long long)value); }
void ignis_print_float(double value) { printf("%g\n", value); }
void ignis_print_bool(int64_t value) { printf("%s\n", value ? "true" : "false"); }
)RT";

struct Options {
  std::string command;
  std::string input;
  std::string output = "a.out";
  std::string emit; // ast | ignis | llvm
  bool optimize = true;
};

void printUsage() {
  llvm::errs()
      << "usage:\n"
      << "  ignis run <file.ig>            JIT-compile and execute main()\n"
      << "  ignis build <file.ig> -o <exe> compile to a native executable\n"
      << "  ignis emit-ir <file.ig> --emit=ast|ignis|llvm\n"
      << "  ignis interp <file.ig>         run the tree-walking interpreter\n"
      << "flags: -O0 | -O2\n";
}

bool readFile(const std::string &path, std::string &out) {
  std::ifstream in(path, std::ios::binary);
  if (!in)
    return false;
  std::ostringstream ss;
  ss << in.rdbuf();
  out = ss.str();
  return true;
}

void loadDialects(MLIRContext &context) {
  context.loadDialect<ignis::IgnisDialect, func::FuncDialect,
                      arith::ArithDialect, scf::SCFDialect,
                      cf::ControlFlowDialect, memref::MemRefDialect,
                      LLVM::LLVMDialect>();
}

void dumpAST(Program &program); // forward

int buildLLVMDialect(ModuleOp module, bool optimize) {
  PassManager pm(module.getContext());
  if (optimize)
    pm.addNestedPass<func::FuncOp>(ignis::createIgnisFoldPass());
  pm.addNestedPass<func::FuncOp>(ignis::createIgnisDCEPass());
  pm.addPass(ignis::createLowerIgnisPass());
  ignis::buildLowerToLLVMPipeline(pm);
  return failed(pm.run(module)) ? 1 : 0;
}

} // namespace

int main(int argc, char **argv) {
  Options opts;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (opts.command.empty() &&
        (arg == "run" || arg == "build" || arg == "emit-ir" ||
         arg == "interp")) {
      opts.command = arg;
    } else if (arg == "-o" && i + 1 < argc) {
      opts.output = argv[++i];
    } else if (arg.rfind("--emit=", 0) == 0) {
      opts.emit = arg.substr(7);
    } else if (arg == "-O0") {
      opts.optimize = false;
    } else if (arg == "-O2") {
      opts.optimize = true;
    } else if (arg == "-c") {
      opts.command = "build";
    } else if (!arg.empty() && arg[0] != '-') {
      opts.input = arg;
    }
  }

  if (opts.command.empty() || opts.input.empty()) {
    printUsage();
    return 2;
  }

  std::string source;
  if (!readFile(opts.input, source)) {
    llvm::errs() << "error: cannot open " << opts.input << "\n";
    return 2;
  }

  ignis::Parser parser(source, opts.input);
  std::unique_ptr<ignis::Program> program = parser.parseProgram();
  if (!program) {
    llvm::errs() << parser.diagnostic() << "\n";
    return 1;
  }

  ignis::Sema sema(opts.input);
  if (!sema.check(*program)) {
    llvm::errs() << sema.diagnostic() << "\n";
    return 1;
  }

  if (opts.command == "interp") {
    ignis::Interpreter interp(*program);
    return static_cast<int>(interp.run());
  }

  if (opts.command == "emit-ir" && opts.emit == "ast") {
    dumpAST(*program);
    return 0;
  }

  MLIRContext context;
  loadDialects(context);

  OwningOpRef<ModuleOp> module =
      ignis::emitModule(context, *program, opts.input);
  if (!module) {
    llvm::errs() << "error: IR generation failed\n";
    return 1;
  }

  if (opts.command == "emit-ir" && (opts.emit.empty() || opts.emit == "ignis")) {
    if (opts.optimize) {
      PassManager pm(&context);
      pm.addNestedPass<func::FuncOp>(ignis::createIgnisFoldPass());
      pm.addNestedPass<func::FuncOp>(ignis::createIgnisDCEPass());
      if (failed(pm.run(*module)))
        return 1;
    }
    module->print(llvm::outs());
    return 0;
  }

  if (buildLLVMDialect(*module, opts.optimize) != 0) {
    llvm::errs() << "error: lowering to the LLVM dialect failed\n";
    return 1;
  }

  if (opts.command == "emit-ir" && opts.emit == "llvm") {
    llvm::LLVMContext llvmContext;
    auto llvmModule = ignis::translateToLLVMIR(*module, llvmContext);
    if (!llvmModule)
      return 1;
    llvmModule->print(llvm::outs(), nullptr);
    return 0;
  }

  if (opts.command == "build") {
    // Materialise the runtime next to the output and compile it in.
    std::string runtimePath = opts.output + ".runtime.c";
    {
      std::ofstream rt(runtimePath);
      rt << kRuntimeSource;
    }
    bool ok =
        ignis::buildExecutable(*module, opts.output, runtimePath, opts.optimize);
    std::remove(runtimePath.c_str());
    if (!ok)
      return 1;
    llvm::outs() << "wrote " << opts.output << "\n";
    return 0;
  }

  // Default: run via the JIT.
  bool ok = true;
  int result = ignis::runJIT(*module, opts.optimize, ok);
  if (!ok)
    return 1;
  return result;
}

namespace {

void dumpExpr(const Expr &e, int indent);

void pad(int n) {
  for (int i = 0; i < n; ++i)
    llvm::outs() << "  ";
}

void dumpExpr(const Expr &e, int indent) {
  pad(indent);
  switch (e.kind) {
  case Expr::Kind::Literal: {
    auto &l = static_cast<const LiteralExpr &>(e);
    llvm::outs() << "Literal:" << ignis::typeName(l.litType) << "\n";
    break;
  }
  case Expr::Kind::VarRef:
    llvm::outs() << "VarRef " << static_cast<const VarRefExpr &>(e).name << "\n";
    break;
  case Expr::Kind::Unary: {
    auto &u = static_cast<const UnaryExpr &>(e);
    llvm::outs() << "Unary " << (u.op == UnaryKind::Neg ? "-" : "!") << "\n";
    dumpExpr(*u.operand, indent + 1);
    break;
  }
  case Expr::Kind::Binary: {
    auto &b = static_cast<const BinaryExpr &>(e);
    llvm::outs() << "Binary " << ignis::binaryKindName(b.op) << "\n";
    dumpExpr(*b.lhs, indent + 1);
    dumpExpr(*b.rhs, indent + 1);
    break;
  }
  case Expr::Kind::Call: {
    auto &c = static_cast<const CallExpr &>(e);
    llvm::outs() << "Call " << c.callee << "\n";
    for (auto &a : c.args)
      dumpExpr(*a, indent + 1);
    break;
  }
  }
}

void dumpStmt(const Stmt &s, int indent) {
  pad(indent);
  switch (s.kind) {
  case Stmt::Kind::Let:
  case Stmt::Kind::Var: {
    auto &d = static_cast<const LetStmt &>(s);
    llvm::outs() << (d.mutableBinding ? "Var " : "Let ") << d.name << "\n";
    dumpExpr(*d.init, indent + 1);
    break;
  }
  case Stmt::Kind::Assign: {
    auto &a = static_cast<const AssignStmt &>(s);
    llvm::outs() << "Assign " << a.name << "\n";
    dumpExpr(*a.value, indent + 1);
    break;
  }
  case Stmt::Kind::If: {
    auto &i = static_cast<const IfStmt &>(s);
    llvm::outs() << "If\n";
    dumpExpr(*i.cond, indent + 1);
    for (auto &st : i.thenBlock.stmts)
      dumpStmt(*st, indent + 1);
    if (i.hasElse)
      for (auto &st : i.elseBlock.stmts)
        dumpStmt(*st, indent + 1);
    break;
  }
  case Stmt::Kind::While: {
    auto &w = static_cast<const WhileStmt &>(s);
    llvm::outs() << "While\n";
    dumpExpr(*w.cond, indent + 1);
    for (auto &st : w.body.stmts)
      dumpStmt(*st, indent + 1);
    break;
  }
  case Stmt::Kind::Return: {
    auto &r = static_cast<const ReturnStmt &>(s);
    llvm::outs() << "Return\n";
    if (r.hasValue)
      dumpExpr(*r.value, indent + 1);
    break;
  }
  case Stmt::Kind::ExprStmt:
    llvm::outs() << "ExprStmt\n";
    dumpExpr(*static_cast<const ExprStmt &>(s).expr, indent + 1);
    break;
  }
}

void dumpAST(Program &program) {
  for (auto &fn : program.functions) {
    llvm::outs() << "Fn " << fn->name << " -> " << ignis::typeName(fn->returnType)
                 << "\n";
    for (auto &st : fn->body.stmts)
      dumpStmt(*st, 1);
  }
}

} // namespace
