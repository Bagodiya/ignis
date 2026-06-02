#include "ignis/IRGen.h"
#include "ignis/IgnisOps.h"

#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Dialect/MemRef/IR/MemRef.h"
#include "mlir/IR/Builders.h"
#include "mlir/IR/Verifier.h"
#include "llvm/ADT/ScopedHashTable.h"
#include "llvm/Support/raw_ostream.h"

using namespace mlir;

namespace ignis {
namespace {

class MLIRGen {
public:
  MLIRGen(MLIRContext &context, std::string filename)
      : builder(&context), file(std::move(filename)) {}

  OwningOpRef<ModuleOp> generate(Program &program) {
    module = ModuleOp::create(loc({0, 0}));
    builder.setInsertionPointToEnd(module.getBody());
    for (auto &fn : program.functions)
      emitFunction(*fn);
    if (failed(verify(module))) {
      module.emitError("module verification failed");
      return nullptr;
    }
    return module;
  }

private:
  struct Symbol {
    Value value; // SSA value for `let`, or the memref slot for `var`.
    bool isMutable;
  };

  Location loc(SourceLoc l) {
    return FileLineColLoc::get(builder.getStringAttr(file), l.line, l.col);
  }

  mlir::Type mapType(Type t) {
    switch (t) {
    case Type::Int: return builder.getI64Type();
    case Type::Float: return builder.getF64Type();
    case Type::Bool: return builder.getI1Type();
    default: return builder.getI64Type();
    }
  }

  void emitFunction(FnDecl &fn) {
    SmallVector<mlir::Type> argTypes;
    for (auto &p : fn.params)
      argTypes.push_back(mapType(p.type));
    SmallVector<mlir::Type> resultTypes;
    if (fn.returnType != Type::Void)
      resultTypes.push_back(mapType(fn.returnType));

    auto fnType = builder.getFunctionType(argTypes, resultTypes);
    auto funcOp = builder.create<func::FuncOp>(loc(fn.loc), fn.name, fnType);

    Block *entry = funcOp.addEntryBlock();
    builder.setInsertionPointToStart(entry);

    symbols.clear();
    scopeStack.clear();
    pushScope();
    for (size_t i = 0; i < fn.params.size(); ++i)
      bind(fn.params[i].name, Symbol{entry->getArgument(i), false});

    emitBlock(fn.body);

    // Ensure the entry block is terminated. With returns restricted to the
    // trailing statement, a non-void function already emitted ignis.return; a
    // void function (or a fallthrough) gets an empty terminator here.
    if (entry->empty() || !entry->back().hasTrait<OpTrait::IsTerminator>()) {
      if (fn.returnType == Type::Void) {
        builder.create<ReturnOp>(loc(fn.loc), ValueRange{});
      } else {
        Value zero = emitZero(loc(fn.loc), fn.returnType);
        builder.create<ReturnOp>(loc(fn.loc), ValueRange{zero});
      }
    }
    popScope();

    builder.setInsertionPointToEnd(module.getBody());
  }

  Value emitZero(Location l, Type t) {
    if (t == Type::Float)
      return builder.create<ConstantOp>(l, builder.getF64Type(),
                                        builder.getF64FloatAttr(0.0));
    if (t == Type::Bool)
      return builder.create<ConstantOp>(l, builder.getI1Type(),
                                        builder.getBoolAttr(false));
    return builder.create<ConstantOp>(
        l, builder.getI64Type(),
        builder.getIntegerAttr(builder.getI64Type(), 0));
  }

  void emitBlock(Block &block) {
    pushScope();
    for (auto &stmt : block.stmts)
      emitStmt(*stmt);
    popScope();
  }

  void emitStmt(Stmt &stmt) {
    switch (stmt.kind) {
    case Stmt::Kind::Let:
    case Stmt::Kind::Var: {
      auto &d = static_cast<LetStmt &>(stmt);
      Value init = emitExpr(*d.init);
      if (d.mutableBinding) {
        Value slot = allocaSlot(loc(d.loc), init.getType());
        builder.create<memref::StoreOp>(loc(d.loc), init, slot, ValueRange{});
        bind(d.name, Symbol{slot, true});
      } else {
        bind(d.name, Symbol{init, false});
      }
      return;
    }
    case Stmt::Kind::Assign: {
      auto &a = static_cast<AssignStmt &>(stmt);
      Value v = emitExpr(*a.value);
      Symbol *s = lookup(a.name);
      builder.create<memref::StoreOp>(loc(a.loc), v, s->value, ValueRange{});
      return;
    }
    case Stmt::Kind::If: {
      auto &i = static_cast<IfStmt &>(stmt);
      Value cond = emitExpr(*i.cond);
      auto ifOp = builder.create<IfOp>(loc(i.loc), cond);
      OpBuilder::InsertionGuard guard(builder);

      Block *thenBlk = builder.createBlock(&ifOp.getThenRegion());
      builder.setInsertionPointToStart(thenBlk);
      emitBlock(i.thenBlock);
      builder.create<YieldOp>(loc(i.loc));

      if (i.hasElse) {
        Block *elseBlk = builder.createBlock(&ifOp.getElseRegion());
        builder.setInsertionPointToStart(elseBlk);
        emitBlock(i.elseBlock);
        builder.create<YieldOp>(loc(i.loc));
      }
      return;
    }
    case Stmt::Kind::While: {
      auto &w = static_cast<WhileStmt &>(stmt);
      auto whileOp = builder.create<WhileOp>(loc(w.loc));
      OpBuilder::InsertionGuard guard(builder);

      Block *condBlk = builder.createBlock(&whileOp.getCondRegion());
      builder.setInsertionPointToStart(condBlk);
      Value cond = emitExpr(*w.cond);
      builder.create<ConditionOp>(loc(w.loc), cond);

      Block *bodyBlk = builder.createBlock(&whileOp.getBodyRegion());
      builder.setInsertionPointToStart(bodyBlk);
      emitBlock(w.body);
      builder.create<YieldOp>(loc(w.loc));
      return;
    }
    case Stmt::Kind::Return: {
      auto &r = static_cast<ReturnStmt &>(stmt);
      if (r.hasValue) {
        Value v = emitExpr(*r.value);
        builder.create<ReturnOp>(loc(r.loc), ValueRange{v});
      } else {
        builder.create<ReturnOp>(loc(r.loc), ValueRange{});
      }
      return;
    }
    case Stmt::Kind::ExprStmt: {
      auto &e = static_cast<ExprStmt &>(stmt);
      emitExpr(*e.expr);
      return;
    }
    }
  }

  Value allocaSlot(Location l, mlir::Type elementType) {
    auto memrefType = MemRefType::get({}, elementType);
    return builder.create<memref::AllocaOp>(l, memrefType);
  }

  Value emitExpr(Expr &expr) {
    switch (expr.kind) {
    case Expr::Kind::Literal:
      return emitLiteral(static_cast<LiteralExpr &>(expr));
    case Expr::Kind::VarRef: {
      auto &v = static_cast<VarRefExpr &>(expr);
      Symbol *s = lookup(v.name);
      if (s->isMutable)
        return builder.create<memref::LoadOp>(loc(v.loc), s->value,
                                              ValueRange{});
      return s->value;
    }
    case Expr::Kind::Unary: {
      auto &u = static_cast<UnaryExpr &>(expr);
      Value operand = emitExpr(*u.operand);
      if (u.op == UnaryKind::Neg)
        return builder.create<NegOp>(loc(u.loc), operand.getType(), operand);
      return builder.create<NotOp>(loc(u.loc), builder.getI1Type(), operand);
    }
    case Expr::Kind::Binary:
      return emitBinary(static_cast<BinaryExpr &>(expr));
    case Expr::Kind::Call:
      return emitCall(static_cast<CallExpr &>(expr));
    }
    return {};
  }

  Value emitLiteral(LiteralExpr &lit) {
    Location l = loc(lit.loc);
    switch (lit.litType) {
    case Type::Int:
      return builder.create<ConstantOp>(
          l, builder.getI64Type(),
          builder.getIntegerAttr(builder.getI64Type(), lit.intValue));
    case Type::Float:
      return builder.create<ConstantOp>(l, builder.getF64Type(),
                                        builder.getF64FloatAttr(lit.floatValue));
    case Type::Bool:
      return builder.create<ConstantOp>(l, builder.getI1Type(),
                                        builder.getBoolAttr(lit.boolValue));
    default:
      return {};
    }
  }

  Value emitBinary(BinaryExpr &b) {
    Location l = loc(b.loc);
    if (b.op == BinaryKind::And || b.op == BinaryKind::Or)
      return emitShortCircuit(b);

    Value lhs = emitExpr(*b.lhs);
    Value rhs = emitExpr(*b.rhs);

    if (isComparison(b.op)) {
      ignis::CmpKind pred;
      switch (b.op) {
      case BinaryKind::Lt: pred = CmpKind::Lt; break;
      case BinaryKind::Le: pred = CmpKind::Le; break;
      case BinaryKind::Gt: pred = CmpKind::Gt; break;
      case BinaryKind::Ge: pred = CmpKind::Ge; break;
      case BinaryKind::Eq: pred = CmpKind::Eq; break;
      default: pred = CmpKind::Ne; break;
      }
      return builder.create<CmpOp>(l, builder.getI1Type(), pred, lhs, rhs);
    }

    ignis::BinaryKind kind;
    switch (b.op) {
    case BinaryKind::Add: kind = ignis::BinaryKind::Add; break;
    case BinaryKind::Sub: kind = ignis::BinaryKind::Sub; break;
    case BinaryKind::Mul: kind = ignis::BinaryKind::Mul; break;
    case BinaryKind::Div: kind = ignis::BinaryKind::Div; break;
    default: kind = ignis::BinaryKind::Mod; break;
    }
    return builder.create<BinaryOp>(l, lhs.getType(), kind, lhs, rhs);
  }

  // Short-circuit && / || lowered through a bool stack slot and an ignis.if.
  Value emitShortCircuit(BinaryExpr &b) {
    Location l = loc(b.loc);
    Value lhs = emitExpr(*b.lhs);
    Value slot = allocaSlot(l, builder.getI1Type());
    builder.create<memref::StoreOp>(l, lhs, slot, ValueRange{});

    auto ifOp = builder.create<IfOp>(l, lhs);
    {
      OpBuilder::InsertionGuard guard(builder);
      if (b.op == BinaryKind::And) {
        // if (lhs) { slot = rhs }
        Block *thenBlk = builder.createBlock(&ifOp.getThenRegion());
        builder.setInsertionPointToStart(thenBlk);
        Value rhs = emitExpr(*b.rhs);
        builder.create<memref::StoreOp>(l, rhs, slot, ValueRange{});
        builder.create<YieldOp>(l);
      } else {
        // if (lhs) {} else { slot = rhs }
        Block *thenBlk = builder.createBlock(&ifOp.getThenRegion());
        builder.setInsertionPointToStart(thenBlk);
        builder.create<YieldOp>(l);
        Block *elseBlk = builder.createBlock(&ifOp.getElseRegion());
        builder.setInsertionPointToStart(elseBlk);
        Value rhs = emitExpr(*b.rhs);
        builder.create<memref::StoreOp>(l, rhs, slot, ValueRange{});
        builder.create<YieldOp>(l);
      }
    }
    return builder.create<memref::LoadOp>(l, slot, ValueRange{});
  }

  Value emitCall(CallExpr &c) {
    Location l = loc(c.loc);
    SmallVector<Value> args;
    for (auto &a : c.args)
      args.push_back(emitExpr(*a));

    if (c.callee == "print") {
      builder.create<PrintOp>(l, args[0]);
      return {};
    }

    auto callee = FlatSymbolRefAttr::get(builder.getContext(), c.callee);
    if (c.type == Type::Void) {
      builder.create<CallOp>(l, TypeRange{}, callee, args);
      return {};
    }
    auto call =
        builder.create<CallOp>(l, TypeRange{mapType(c.type)}, callee, args);
    return call.getResult();
  }

  void pushScope() { scopeStack.emplace_back(); }
  void popScope() {
    for (auto &name : scopeStack.back())
      symbols[name].pop_back();
    scopeStack.pop_back();
  }
  void bind(const std::string &name, Symbol sym) {
    symbols[name].push_back(sym);
    scopeStack.back().push_back(name);
  }
  Symbol *lookup(const std::string &name) {
    auto it = symbols.find(name);
    if (it == symbols.end() || it->second.empty())
      return nullptr;
    return &it->second.back();
  }

  OpBuilder builder;
  ModuleOp module;
  std::string file;
  std::unordered_map<std::string, std::vector<Symbol>> symbols;
  std::vector<std::vector<std::string>> scopeStack;
};

} // namespace

OwningOpRef<ModuleOp> emitModule(MLIRContext &context, Program &program,
                                 const std::string &filename) {
  MLIRGen gen(context, filename);
  return gen.generate(program);
}

} // namespace ignis
