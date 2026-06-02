#ifndef IGNIS_LEXER_H
#define IGNIS_LEXER_H

#include "ignis/AST.h"
#include <string>

namespace ignis {

enum class Tok {
  Eof,
  Identifier,
  IntLiteral,
  FloatLiteral,
  KwFn, KwLet, KwVar, KwIf, KwElse, KwWhile, KwReturn,
  KwInt, KwFloat, KwBool, KwTrue, KwFalse,
  LParen, RParen, LBrace, RBrace,
  Comma, Colon, Semicolon, Arrow,
  Plus, Minus, Star, Slash, Percent,
  Lt, Le, Gt, Ge, EqEq, BangEq,
  AmpAmp, PipePipe, Bang, Eq,
  Error
};

struct Token {
  Tok kind;
  std::string text;
  SourceLoc loc;
  long long intValue = 0;
  double floatValue = 0.0;
};

class Lexer {
public:
  explicit Lexer(std::string source);
  Token next();

private:
  char peek() const;
  char peek2() const;
  char advance();
  bool match(char expected);
  void skipWhitespaceAndComments();
  Token make(Tok kind, std::string text);
  Token identifierOrKeyword();
  Token number();

  std::string src;
  size_t pos = 0;
  int line = 1;
  int col = 1;
};

const char *tokenName(Tok kind);

} // namespace ignis

#endif
