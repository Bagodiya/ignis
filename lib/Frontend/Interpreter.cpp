#include "ignis/Interpreter.h"

#include <cmath>
#include <cstdio>
#include <sstream>

namespace ignis {

FnDecl *Interpreter::findFunction(const std::string &name) {
  for (auto &fn : prog.functions)
    if (fn->name == name)
      return fn.get();
  return nullptr;
}

long long Interpreter::run(std::string *capture) {
  out = capture;
  FnDecl *main = findFunction("main");
  if (!main) {
    errorFlag = true;
    errorMessage = "no main function";
    return 0;
  }
  Value result = callFunction(*main, {});
  return result.i;
}

Interpreter::Value Interpreter::callFunction(FnDecl &fn,
                                             std::vector<Value> args) {
  scopes.emplace_back();
  for (size_t i = 0; i < fn.params.size(); ++i)
    scopes.back()[fn.params[i].name] = args[i];
  returnSlot = Value{};
  execBlock(fn.body);
  scopes.pop_back();
  return returnSlot;
}

bool Interpreter::truthy(const Value &v) { return v.i != 0; }

Interpreter::Flow Interpreter::execBlock(Block &block) {
  scopes.emplace_back();
  for (auto &stmt : block.stmts) {
    if (execStmt(*stmt) == Flow::Return) {
      scopes.pop_back();
      return Flow::Return;
    }
  }
  scopes.pop_back();
  return Flow::Normal;
}

Interpreter::Flow Interpreter::execStmt(Stmt &stmt) {
  switch (stmt.kind) {
  case Stmt::Kind::Let:
  case Stmt::Kind::Var: {
    auto &d = static_cast<LetStmt &>(stmt);
    scopes.back()[d.name] = evalExpr(*d.init);
    return Flow::Normal;
  }
  case Stmt::Kind::Assign: {
    auto &a = static_cast<AssignStmt &>(stmt);
    Value v = evalExpr(*a.value);
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
      auto found = it->find(a.name);
      if (found != it->end()) {
        found->second = v;
        break;
      }
    }
    return Flow::Normal;
  }
  case Stmt::Kind::If: {
    auto &i = static_cast<IfStmt &>(stmt);
    if (truthy(evalExpr(*i.cond)))
      return execBlock(i.thenBlock);
    if (i.hasElse)
      return execBlock(i.elseBlock);
    return Flow::Normal;
  }
  case Stmt::Kind::While: {
    auto &w = static_cast<WhileStmt &>(stmt);
    while (truthy(evalExpr(*w.cond))) {
      if (execBlock(w.body) == Flow::Return)
        return Flow::Return;
    }
    return Flow::Normal;
  }
  case Stmt::Kind::Return: {
    auto &r = static_cast<ReturnStmt &>(stmt);
    if (r.hasValue)
      returnSlot = evalExpr(*r.value);
    return Flow::Return;
  }
  case Stmt::Kind::ExprStmt: {
    auto &e = static_cast<ExprStmt &>(stmt);
    evalExpr(*e.expr);
    return Flow::Normal;
  }
  }
  return Flow::Normal;
}

Interpreter::Value Interpreter::evalExpr(Expr &expr) {
  switch (expr.kind) {
  case Expr::Kind::Literal: {
    auto &l = static_cast<LiteralExpr &>(expr);
    Value v;
    v.type = l.litType;
    if (l.litType == Type::Int)
      v.i = l.intValue;
    else if (l.litType == Type::Float)
      v.f = l.floatValue;
    else
      v.i = l.boolValue ? 1 : 0;
    return v;
  }
  case Expr::Kind::VarRef: {
    auto &r = static_cast<VarRefExpr &>(expr);
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
      auto found = it->find(r.name);
      if (found != it->end())
        return found->second;
    }
    return Value{};
  }
  case Expr::Kind::Unary: {
    auto &u = static_cast<UnaryExpr &>(expr);
    Value o = evalExpr(*u.operand);
    if (u.op == UnaryKind::Neg) {
      if (o.type == Type::Float)
        o.f = -o.f;
      else
        o.i = -o.i;
    } else {
      o.i = o.i ? 0 : 1;
    }
    return o;
  }
  case Expr::Kind::Binary: {
    auto &b = static_cast<BinaryExpr &>(expr);
    if (b.op == BinaryKind::And) {
      Value l = evalExpr(*b.lhs);
      if (!truthy(l)) {
        Value v; v.type = Type::Bool; v.i = 0; return v;
      }
      Value r = evalExpr(*b.rhs);
      Value v; v.type = Type::Bool; v.i = truthy(r) ? 1 : 0; return v;
    }
    if (b.op == BinaryKind::Or) {
      Value l = evalExpr(*b.lhs);
      if (truthy(l)) {
        Value v; v.type = Type::Bool; v.i = 1; return v;
      }
      Value r = evalExpr(*b.rhs);
      Value v; v.type = Type::Bool; v.i = truthy(r) ? 1 : 0; return v;
    }
    Value l = evalExpr(*b.lhs);
    Value r = evalExpr(*b.rhs);
    bool isFloat = l.type == Type::Float;
    Value v;
    auto cmp = [&](bool result) {
      v.type = Type::Bool;
      v.i = result ? 1 : 0;
    };
    switch (b.op) {
    case BinaryKind::Add:
      v.type = l.type;
      if (isFloat) v.f = l.f + r.f; else v.i = l.i + r.i; break;
    case BinaryKind::Sub:
      v.type = l.type;
      if (isFloat) v.f = l.f - r.f; else v.i = l.i - r.i; break;
    case BinaryKind::Mul:
      v.type = l.type;
      if (isFloat) v.f = l.f * r.f; else v.i = l.i * r.i; break;
    case BinaryKind::Div:
      v.type = l.type;
      if (isFloat) v.f = l.f / r.f; else v.i = l.i / r.i; break;
    case BinaryKind::Mod:
      v.type = l.type; v.i = l.i % r.i; break;
    case BinaryKind::Lt:
      cmp(isFloat ? l.f < r.f : l.i < r.i); break;
    case BinaryKind::Le:
      cmp(isFloat ? l.f <= r.f : l.i <= r.i); break;
    case BinaryKind::Gt:
      cmp(isFloat ? l.f > r.f : l.i > r.i); break;
    case BinaryKind::Ge:
      cmp(isFloat ? l.f >= r.f : l.i >= r.i); break;
    case BinaryKind::Eq:
      cmp(isFloat ? l.f == r.f : l.i == r.i); break;
    case BinaryKind::Ne:
      cmp(isFloat ? l.f != r.f : l.i != r.i); break;
    default:
      break;
    }
    return v;
  }
  case Expr::Kind::Call: {
    auto &c = static_cast<CallExpr &>(expr);
    if (c.callee == "print") {
      Value v = evalExpr(*c.args[0]);
      char buf[64];
      if (v.type == Type::Float)
        std::snprintf(buf, sizeof(buf), "%g\n", v.f);
      else if (v.type == Type::Bool)
        std::snprintf(buf, sizeof(buf), "%s\n", v.i ? "true" : "false");
      else
        std::snprintf(buf, sizeof(buf), "%lld\n", (long long)v.i);
      if (out)
        *out += buf;
      else
        std::fputs(buf, stdout);
      return Value{};
    }
    FnDecl *fn = findFunction(c.callee);
    std::vector<Value> args;
    for (auto &a : c.args)
      args.push_back(evalExpr(*a));
    return callFunction(*fn, std::move(args));
  }
  }
  return Value{};
}

} // namespace ignis
