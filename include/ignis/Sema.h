#ifndef IGNIS_SEMA_H
#define IGNIS_SEMA_H

#include "ignis/AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace ignis {

struct FnSignature {
  std::vector<Type> paramTypes;
  Type returnType;
};

class Sema {
public:
  explicit Sema(std::string filename) : file(std::move(filename)) {}

  // Type-checks and annotates the program in place. Returns true on success.
  bool check(Program &program);

  const std::string &diagnostic() const { return errorMessage; }

private:
  struct Binding {
    Type type;
    bool mutableBinding;
  };

  void pushScope();
  void popScope();
  bool declare(const std::string &name, Type type, bool isMutable, SourceLoc loc);
  Binding *lookup(const std::string &name);

  bool checkFunction(FnDecl &fn);
  bool checkBlock(Block &block, bool &returns, bool topLevel);
  bool checkStmt(Stmt &stmt, bool &returns);
  bool checkExpr(Expr &expr);

  bool error(const std::string &message, SourceLoc loc);

  std::string file;
  std::string errorMessage;
  std::vector<std::unordered_map<std::string, Binding>> scopes;
  std::unordered_map<std::string, FnSignature> functions;
  Type currentReturnType = Type::Void;
};

} // namespace ignis

#endif
