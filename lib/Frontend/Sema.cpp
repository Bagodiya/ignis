#include "ignis/Sema.h"

#include <sstream>

namespace ignis {

bool Sema::error(const std::string &message, SourceLoc loc) {
  std::ostringstream os;
  os << file << ":" << loc.line << ":" << loc.col << ": error: " << message;
  errorMessage = os.str();
  return false;
}

void Sema::pushScope() { scopes.emplace_back(); }
void Sema::popScope() { scopes.pop_back(); }

bool Sema::declare(const std::string &name, Type type, bool isMutable,
                   SourceLoc loc) {
  auto &scope = scopes.back();
  if (scope.count(name))
    return error("redeclaration of '" + name + "'", loc);
  scope[name] = Binding{type, isMutable};
  return true;
}

Sema::Binding *Sema::lookup(const std::string &name) {
  for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
    auto found = it->find(name);
    if (found != it->end())
      return &found->second;
  }
  return nullptr;
}

bool Sema::check(Program &program) {
  // Pre-register signatures so calls can be forward references.
  for (auto &fn : program.functions) {
    if (functions.count(fn->name))
      return error("redefinition of function '" + fn->name + "'", fn->loc);
    FnSignature sig;
    sig.returnType = fn->returnType;
    for (auto &p : fn->params)
      sig.paramTypes.push_back(p.type);
    functions[fn->name] = sig;
  }

  bool hasMain = false;
  for (auto &fn : program.functions) {
    if (fn->name == "main") {
      hasMain = true;
      if (!fn->params.empty())
        return error("main must take no parameters", fn->loc);
      if (fn->returnType != Type::Int)
        return error("main must return int", fn->loc);
    }
    if (!checkFunction(*fn))
      return false;
  }
  if (!hasMain)
    return error("program has no 'main' function", {0, 0});
  return true;
}

bool Sema::checkFunction(FnDecl &fn) {
  currentReturnType = fn.returnType;
  pushScope();
  for (auto &p : fn.params) {
    if (!declare(p.name, p.type, false, p.loc)) {
      popScope();
      return false;
    }
  }
  bool returns = false;
  if (!checkBlock(fn.body, returns, /*topLevel=*/true)) {
    popScope();
    return false;
  }
  popScope();
  if (fn.returnType != Type::Void && !returns)
    return error("function '" + fn.name +
                     "' must end with a 'return' statement",
                 fn.loc);
  return true;
}

bool Sema::checkBlock(Block &block, bool &returns, bool topLevel) {
  pushScope();
  returns = false;
  for (size_t i = 0; i < block.stmts.size(); ++i) {
    Stmt &stmt = *block.stmts[i];
    bool isReturn = stmt.kind == Stmt::Kind::Return;
    if (isReturn && !topLevel) {
      popScope();
      return error("'return' is only allowed at the top level of a function "
                   "body (early returns inside if/while are not supported)",
                   stmt.loc);
    }
    if (isReturn && topLevel && i + 1 != block.stmts.size()) {
      popScope();
      return error("'return' must be the last statement in the function body",
                   stmt.loc);
    }
    bool stmtReturns = false;
    if (!checkStmt(stmt, stmtReturns)) {
      popScope();
      return false;
    }
    if (stmtReturns)
      returns = true;
  }
  popScope();
  return true;
}

bool Sema::checkStmt(Stmt &stmt, bool &returns) {
  returns = false;
  switch (stmt.kind) {
  case Stmt::Kind::Let: {
    auto &d = static_cast<LetStmt &>(stmt);
    if (!checkExpr(*d.init))
      return false;
    Type t = d.init->type;
    if (d.hasDeclaredType && d.declaredType != t)
      return error(std::string("cannot bind value of type ") + typeName(t) +
                       " to '" + d.name + "' declared as " +
                       typeName(d.declaredType),
                   d.loc);
    if (d.hasDeclaredType)
      t = d.declaredType;
    return declare(d.name, t, d.mutableBinding, d.loc);
  }
  case Stmt::Kind::Assign: {
    auto &a = static_cast<AssignStmt &>(stmt);
    Binding *b = lookup(a.name);
    if (!b)
      return error("assignment to undeclared variable '" + a.name + "'", a.loc);
    if (!b->mutableBinding)
      return error("cannot assign to immutable binding '" + a.name +
                       "' (declared with 'let')",
                   a.loc);
    if (!checkExpr(*a.value))
      return false;
    if (a.value->type != b->type)
      return error(std::string("cannot assign value of type ") +
                       typeName(a.value->type) + " to '" + a.name +
                       "' of type " + typeName(b->type),
                   a.loc);
    return true;
  }
  case Stmt::Kind::If: {
    auto &i = static_cast<IfStmt &>(stmt);
    if (!checkExpr(*i.cond))
      return false;
    if (i.cond->type != Type::Bool)
      return error("if condition must be bool", i.loc);
    bool thenReturns = false, elseReturns = false;
    if (!checkBlock(i.thenBlock, thenReturns, /*topLevel=*/false))
      return false;
    if (i.hasElse) {
      if (!checkBlock(i.elseBlock, elseReturns, /*topLevel=*/false))
        return false;
    }
    return true;
  }
  case Stmt::Kind::While: {
    auto &w = static_cast<WhileStmt &>(stmt);
    if (!checkExpr(*w.cond))
      return false;
    if (w.cond->type != Type::Bool)
      return error("while condition must be bool", w.loc);
    bool bodyReturns = false;
    return checkBlock(w.body, bodyReturns, /*topLevel=*/false);
  }
  case Stmt::Kind::Return: {
    auto &r = static_cast<ReturnStmt &>(stmt);
    returns = true;
    if (r.hasValue) {
      if (!checkExpr(*r.value))
        return false;
      if (currentReturnType == Type::Void)
        return error("returning a value from a void function", r.loc);
      if (r.value->type != currentReturnType)
        return error(std::string("return type mismatch: expected ") +
                         typeName(currentReturnType) + ", got " +
                         typeName(r.value->type),
                     r.loc);
    } else if (currentReturnType != Type::Void) {
      return error(std::string("expected return value of type ") +
                       typeName(currentReturnType),
                   r.loc);
    }
    return true;
  }
  case Stmt::Kind::Var:
    // Var uses the LetStmt node; handled by Kind::Let path above.
    return true;
  case Stmt::Kind::ExprStmt: {
    auto &e = static_cast<ExprStmt &>(stmt);
    return checkExpr(*e.expr);
  }
  }
  return true;
}

bool Sema::checkExpr(Expr &expr) {
  switch (expr.kind) {
  case Expr::Kind::Literal: {
    auto &l = static_cast<LiteralExpr &>(expr);
    expr.type = l.litType;
    return true;
  }
  case Expr::Kind::VarRef: {
    auto &v = static_cast<VarRefExpr &>(expr);
    Binding *b = lookup(v.name);
    if (!b)
      return error("use of undeclared variable '" + v.name + "'", v.loc);
    expr.type = b->type;
    return true;
  }
  case Expr::Kind::Unary: {
    auto &u = static_cast<UnaryExpr &>(expr);
    if (!checkExpr(*u.operand))
      return false;
    if (u.op == UnaryKind::Neg) {
      if (u.operand->type != Type::Int && u.operand->type != Type::Float)
        return error("unary '-' requires int or float", u.loc);
      expr.type = u.operand->type;
    } else {
      if (u.operand->type != Type::Bool)
        return error("unary '!' requires bool", u.loc);
      expr.type = Type::Bool;
    }
    return true;
  }
  case Expr::Kind::Binary: {
    auto &b = static_cast<BinaryExpr &>(expr);
    if (!checkExpr(*b.lhs) || !checkExpr(*b.rhs))
      return false;
    Type lt = b.lhs->type, rt = b.rhs->type;
    if (isLogical(b.op)) {
      if (lt != Type::Bool || rt != Type::Bool)
        return error("logical operator requires bool operands", b.loc);
      expr.type = Type::Bool;
      return true;
    }
    if (lt != rt)
      return error(std::string("type mismatch in binary expression: ") +
                       typeName(lt) + " vs " + typeName(rt),
                   b.loc);
    if (isComparison(b.op)) {
      expr.type = Type::Bool;
      return true;
    }
    // Arithmetic.
    if (lt != Type::Int && lt != Type::Float)
      return error("arithmetic requires int or float operands", b.loc);
    if (b.op == BinaryKind::Mod && lt != Type::Int)
      return error("'%' requires int operands", b.loc);
    expr.type = lt;
    return true;
  }
  case Expr::Kind::Call: {
    auto &c = static_cast<CallExpr &>(expr);
    if (c.callee == "print") {
      if (c.args.size() != 1)
        return error("print expects exactly one argument", c.loc);
      if (!checkExpr(*c.args[0]))
        return false;
      expr.type = Type::Void;
      return true;
    }
    auto it = functions.find(c.callee);
    if (it == functions.end())
      return error("call to undeclared function '" + c.callee + "'", c.loc);
    const FnSignature &sig = it->second;
    if (sig.paramTypes.size() != c.args.size())
      return error("call to '" + c.callee + "' expects " +
                       std::to_string(sig.paramTypes.size()) +
                       " argument(s), got " + std::to_string(c.args.size()),
                   c.loc);
    for (size_t i = 0; i < c.args.size(); ++i) {
      if (!checkExpr(*c.args[i]))
        return false;
      if (c.args[i]->type != sig.paramTypes[i])
        return error("argument " + std::to_string(i + 1) + " to '" + c.callee +
                         "' has type " + typeName(c.args[i]->type) +
                         ", expected " + typeName(sig.paramTypes[i]),
                     c.loc);
    }
    expr.type = sig.returnType;
    return true;
  }
  }
  return true;
}

} // namespace ignis
