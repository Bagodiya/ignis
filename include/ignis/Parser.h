#ifndef IGNIS_PARSER_H
#define IGNIS_PARSER_H

#include "ignis/AST.h"
#include "ignis/Lexer.h"
#include <memory>
#include <string>

namespace ignis {

class Parser {
public:
  Parser(std::string source, std::string filename);

  // Returns nullptr on error; check hadError() and diagnostic().
  std::unique_ptr<Program> parseProgram();

  bool hadError() const { return errorFlag; }
  const std::string &diagnostic() const { return errorMessage; }

private:
  void advance();
  bool check(Tok kind) const;
  bool accept(Tok kind);
  bool expect(Tok kind, const char *what);
  [[noreturn]] void fail(const std::string &message, SourceLoc loc);

  std::unique_ptr<FnDecl> parseFunction();
  Type parseType();
  Block parseBlock();
  StmtPtr parseStmt();
  StmtPtr parseLetOrVar(bool isMutable);
  StmtPtr parseIf();
  StmtPtr parseWhile();
  StmtPtr parseReturn();

  ExprPtr parseExpr(int minPrec);
  ExprPtr parseUnary();
  ExprPtr parsePrimary();

  Lexer lexer;
  Token cur;
  std::string file;
  bool errorFlag = false;
  std::string errorMessage;

  struct ParseError {};
};

} // namespace ignis

#endif
