#ifndef IGNIS_INTERPRETER_H
#define IGNIS_INTERPRETER_H

#include "ignis/AST.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace ignis {

// A tree-walking interpreter used as a correctness oracle for the JIT/AOT
// backends and as the baseline in the benchmarks.
class Interpreter {
public:
  explicit Interpreter(Program &program) : prog(program) {}

  // Runs main() and returns its integer result. Output from print() is written
  // to the provided string instead of stdout when capture is non-null.
  long long run(std::string *capture = nullptr);

  bool hadError() const { return errorFlag; }
  const std::string &diagnostic() const { return errorMessage; }

private:
  struct Value {
    Type type = Type::Int;
    long long i = 0;
    double f = 0.0;
  };

  enum class Flow { Normal, Return };

  Value evalExpr(Expr &expr);
  Flow execBlock(Block &block);
  Flow execStmt(Stmt &stmt);
  bool truthy(const Value &v);

  FnDecl *findFunction(const std::string &name);
  Value callFunction(FnDecl &fn, std::vector<Value> args);

  Program &prog;
  std::vector<std::unordered_map<std::string, Value>> scopes;
  Value returnSlot;
  std::string *out = nullptr;
  bool errorFlag = false;
  std::string errorMessage;
};

} // namespace ignis

#endif
