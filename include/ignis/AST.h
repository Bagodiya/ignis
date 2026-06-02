#ifndef IGNIS_AST_H
#define IGNIS_AST_H

#include <memory>
#include <string>
#include <vector>

namespace ignis {

struct SourceLoc {
  int line = 0;
  int col = 0;
};

enum class Type { Unknown, Int, Float, Bool, Void };

const char *typeName(Type t);

enum class BinaryKind {
  Add, Sub, Mul, Div, Mod,
  Lt, Le, Gt, Ge, Eq, Ne,
  And, Or
};

enum class UnaryKind { Neg, Not };

bool isComparison(BinaryKind k);
bool isLogical(BinaryKind k);
const char *binaryKindName(BinaryKind k);

struct Expr {
  enum class Kind { Literal, VarRef, Binary, Unary, Call };
  Kind kind;
  SourceLoc loc;
  Type type = Type::Unknown;
  explicit Expr(Kind k, SourceLoc l) : kind(k), loc(l) {}
  virtual ~Expr() = default;
};
using ExprPtr = std::unique_ptr<Expr>;

struct LiteralExpr : Expr {
  Type litType;
  long long intValue = 0;
  double floatValue = 0.0;
  bool boolValue = false;
  LiteralExpr(SourceLoc l, Type t) : Expr(Kind::Literal, l), litType(t) {}
};

struct VarRefExpr : Expr {
  std::string name;
  VarRefExpr(SourceLoc l, std::string n)
      : Expr(Kind::VarRef, l), name(std::move(n)) {}
};

struct BinaryExpr : Expr {
  BinaryKind op;
  ExprPtr lhs;
  ExprPtr rhs;
  BinaryExpr(SourceLoc l, BinaryKind o, ExprPtr a, ExprPtr b)
      : Expr(Kind::Binary, l), op(o), lhs(std::move(a)), rhs(std::move(b)) {}
};

struct UnaryExpr : Expr {
  UnaryKind op;
  ExprPtr operand;
  UnaryExpr(SourceLoc l, UnaryKind o, ExprPtr e)
      : Expr(Kind::Unary, l), op(o), operand(std::move(e)) {}
};

struct CallExpr : Expr {
  std::string callee;
  std::vector<ExprPtr> args;
  CallExpr(SourceLoc l, std::string c)
      : Expr(Kind::Call, l), callee(std::move(c)) {}
};

struct Stmt {
  enum class Kind { Let, Var, Assign, If, While, Return, ExprStmt };
  Kind kind;
  SourceLoc loc;
  explicit Stmt(Kind k, SourceLoc l) : kind(k), loc(l) {}
  virtual ~Stmt() = default;
};
using StmtPtr = std::unique_ptr<Stmt>;

struct Block {
  std::vector<StmtPtr> stmts;
};

struct LetStmt : Stmt {
  std::string name;
  Type declaredType = Type::Unknown;
  bool hasDeclaredType = false;
  ExprPtr init;
  bool mutableBinding;
  LetStmt(SourceLoc l, bool isMutable)
      : Stmt(Kind::Let, l), mutableBinding(isMutable) {}
};

struct AssignStmt : Stmt {
  std::string name;
  ExprPtr value;
  AssignStmt(SourceLoc l) : Stmt(Kind::Assign, l) {}
};

struct IfStmt : Stmt {
  ExprPtr cond;
  Block thenBlock;
  Block elseBlock;
  bool hasElse = false;
  IfStmt(SourceLoc l) : Stmt(Kind::If, l) {}
};

struct WhileStmt : Stmt {
  ExprPtr cond;
  Block body;
  WhileStmt(SourceLoc l) : Stmt(Kind::While, l) {}
};

struct ReturnStmt : Stmt {
  ExprPtr value;
  bool hasValue = false;
  ReturnStmt(SourceLoc l) : Stmt(Kind::Return, l) {}
};

struct ExprStmt : Stmt {
  ExprPtr expr;
  ExprStmt(SourceLoc l) : Stmt(Kind::ExprStmt, l) {}
};

struct Param {
  std::string name;
  Type type;
  SourceLoc loc;
};

struct FnDecl {
  std::string name;
  std::vector<Param> params;
  Type returnType = Type::Void;
  Block body;
  SourceLoc loc;
};

struct Program {
  std::vector<std::unique_ptr<FnDecl>> functions;
};

} // namespace ignis

#endif
