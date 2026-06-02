#include "ignis/Lexer.h"

#include <cctype>
#include <unordered_map>

namespace ignis {

const char *typeName(Type t) {
  switch (t) {
  case Type::Int: return "int";
  case Type::Float: return "float";
  case Type::Bool: return "bool";
  case Type::Void: return "void";
  case Type::Unknown: return "<unknown>";
  }
  return "<unknown>";
}

bool isComparison(BinaryKind k) {
  switch (k) {
  case BinaryKind::Lt:
  case BinaryKind::Le:
  case BinaryKind::Gt:
  case BinaryKind::Ge:
  case BinaryKind::Eq:
  case BinaryKind::Ne:
    return true;
  default:
    return false;
  }
}

bool isLogical(BinaryKind k) {
  return k == BinaryKind::And || k == BinaryKind::Or;
}

const char *binaryKindName(BinaryKind k) {
  switch (k) {
  case BinaryKind::Add: return "add";
  case BinaryKind::Sub: return "sub";
  case BinaryKind::Mul: return "mul";
  case BinaryKind::Div: return "div";
  case BinaryKind::Mod: return "mod";
  case BinaryKind::Lt: return "lt";
  case BinaryKind::Le: return "le";
  case BinaryKind::Gt: return "gt";
  case BinaryKind::Ge: return "ge";
  case BinaryKind::Eq: return "eq";
  case BinaryKind::Ne: return "ne";
  case BinaryKind::And: return "and";
  case BinaryKind::Or: return "or";
  }
  return "?";
}

Lexer::Lexer(std::string source) : src(std::move(source)) {}

char Lexer::peek() const { return pos < src.size() ? src[pos] : '\0'; }

char Lexer::peek2() const {
  return pos + 1 < src.size() ? src[pos + 1] : '\0';
}

char Lexer::advance() {
  char c = src[pos++];
  if (c == '\n') {
    line++;
    col = 1;
  } else {
    col++;
  }
  return c;
}

bool Lexer::match(char expected) {
  if (peek() != expected)
    return false;
  advance();
  return true;
}

void Lexer::skipWhitespaceAndComments() {
  for (;;) {
    char c = peek();
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      advance();
    } else if (c == '/' && peek2() == '/') {
      while (peek() != '\n' && peek() != '\0')
        advance();
    } else if (c == '/' && peek2() == '*') {
      advance();
      advance();
      while (!(peek() == '*' && peek2() == '/') && peek() != '\0')
        advance();
      if (peek() != '\0') {
        advance();
        advance();
      }
    } else {
      return;
    }
  }
}

Token Lexer::make(Tok kind, std::string text) {
  Token t;
  t.kind = kind;
  t.text = std::move(text);
  t.loc = {line, col};
  return t;
}

Token Lexer::identifierOrKeyword() {
  int startLine = line, startCol = col;
  std::string text;
  while (std::isalnum((unsigned char)peek()) || peek() == '_')
    text += advance();

  static const std::unordered_map<std::string, Tok> keywords = {
      {"fn", Tok::KwFn},       {"let", Tok::KwLet},
      {"var", Tok::KwVar},     {"if", Tok::KwIf},
      {"else", Tok::KwElse},   {"while", Tok::KwWhile},
      {"return", Tok::KwReturn}, {"int", Tok::KwInt},
      {"float", Tok::KwFloat}, {"bool", Tok::KwBool},
      {"true", Tok::KwTrue},   {"false", Tok::KwFalse}};

  Token t;
  auto it = keywords.find(text);
  t.kind = it == keywords.end() ? Tok::Identifier : it->second;
  t.text = text;
  t.loc = {startLine, startCol};
  return t;
}

Token Lexer::number() {
  int startLine = line, startCol = col;
  std::string text;
  bool isFloat = false;
  while (std::isdigit((unsigned char)peek()))
    text += advance();
  if (peek() == '.' && std::isdigit((unsigned char)peek2())) {
    isFloat = true;
    text += advance();
    while (std::isdigit((unsigned char)peek()))
      text += advance();
  }

  Token t;
  t.text = text;
  t.loc = {startLine, startCol};
  if (isFloat) {
    t.kind = Tok::FloatLiteral;
    t.floatValue = std::stod(text);
  } else {
    t.kind = Tok::IntLiteral;
    t.intValue = std::stoll(text);
  }
  return t;
}

Token Lexer::next() {
  skipWhitespaceAndComments();
  if (peek() == '\0')
    return make(Tok::Eof, "");

  char c = peek();
  if (std::isalpha((unsigned char)c) || c == '_')
    return identifierOrKeyword();
  if (std::isdigit((unsigned char)c))
    return number();

  int startLine = line, startCol = col;
  advance();
  auto sym = [&](Tok k, std::string s) {
    Token t;
    t.kind = k;
    t.text = std::move(s);
    t.loc = {startLine, startCol};
    return t;
  };

  switch (c) {
  case '(': return sym(Tok::LParen, "(");
  case ')': return sym(Tok::RParen, ")");
  case '{': return sym(Tok::LBrace, "{");
  case '}': return sym(Tok::RBrace, "}");
  case ',': return sym(Tok::Comma, ",");
  case ':': return sym(Tok::Colon, ":");
  case ';': return sym(Tok::Semicolon, ";");
  case '+': return sym(Tok::Plus, "+");
  case '*': return sym(Tok::Star, "*");
  case '/': return sym(Tok::Slash, "/");
  case '%': return sym(Tok::Percent, "%");
  case '-':
    if (match('>'))
      return sym(Tok::Arrow, "->");
    return sym(Tok::Minus, "-");
  case '<':
    if (match('='))
      return sym(Tok::Le, "<=");
    return sym(Tok::Lt, "<");
  case '>':
    if (match('='))
      return sym(Tok::Ge, ">=");
    return sym(Tok::Gt, ">");
  case '=':
    if (match('='))
      return sym(Tok::EqEq, "==");
    return sym(Tok::Eq, "=");
  case '!':
    if (match('='))
      return sym(Tok::BangEq, "!=");
    return sym(Tok::Bang, "!");
  case '&':
    if (match('&'))
      return sym(Tok::AmpAmp, "&&");
    return sym(Tok::Error, "&");
  case '|':
    if (match('|'))
      return sym(Tok::PipePipe, "||");
    return sym(Tok::Error, "|");
  default:
    return sym(Tok::Error, std::string(1, c));
  }
}

const char *tokenName(Tok kind) {
  switch (kind) {
  case Tok::Eof: return "end of file";
  case Tok::Identifier: return "identifier";
  case Tok::IntLiteral: return "int literal";
  case Tok::FloatLiteral: return "float literal";
  case Tok::KwFn: return "'fn'";
  case Tok::KwLet: return "'let'";
  case Tok::KwVar: return "'var'";
  case Tok::KwIf: return "'if'";
  case Tok::KwElse: return "'else'";
  case Tok::KwWhile: return "'while'";
  case Tok::KwReturn: return "'return'";
  case Tok::KwInt: return "'int'";
  case Tok::KwFloat: return "'float'";
  case Tok::KwBool: return "'bool'";
  case Tok::KwTrue: return "'true'";
  case Tok::KwFalse: return "'false'";
  case Tok::LParen: return "'('";
  case Tok::RParen: return "')'";
  case Tok::LBrace: return "'{'";
  case Tok::RBrace: return "'}'";
  case Tok::Comma: return "','";
  case Tok::Colon: return "':'";
  case Tok::Semicolon: return "';'";
  case Tok::Arrow: return "'->'";
  case Tok::Plus: return "'+'";
  case Tok::Minus: return "'-'";
  case Tok::Star: return "'*'";
  case Tok::Slash: return "'/'";
  case Tok::Percent: return "'%'";
  case Tok::Lt: return "'<'";
  case Tok::Le: return "'<='";
  case Tok::Gt: return "'>'";
  case Tok::Ge: return "'>='";
  case Tok::EqEq: return "'=='";
  case Tok::BangEq: return "'!='";
  case Tok::AmpAmp: return "'&&'";
  case Tok::PipePipe: return "'||'";
  case Tok::Bang: return "'!'";
  case Tok::Eq: return "'='";
  case Tok::Error: return "invalid token";
  }
  return "token";
}

} // namespace ignis
