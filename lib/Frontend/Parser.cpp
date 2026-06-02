#include "ignis/Parser.h"

#include <sstream>

namespace ignis {

Parser::Parser(std::string source, std::string filename)
    : lexer(std::move(source)), file(std::move(filename)) {
  cur = lexer.next();
}

void Parser::advance() { cur = lexer.next(); }

bool Parser::check(Tok kind) const { return cur.kind == kind; }

bool Parser::accept(Tok kind) {
  if (check(kind)) {
    advance();
    return true;
  }
  return false;
}

bool Parser::expect(Tok kind, const char *what) {
  if (check(kind)) {
    advance();
    return true;
  }
  std::ostringstream os;
  os << "expected " << what << " but found " << tokenName(cur.kind);
  fail(os.str(), cur.loc);
}

void Parser::fail(const std::string &message, SourceLoc loc) {
  std::ostringstream os;
  os << file << ":" << loc.line << ":" << loc.col << ": error: " << message;
  errorFlag = true;
  errorMessage = os.str();
  throw ParseError{};
}

std::unique_ptr<Program> Parser::parseProgram() {
  auto program = std::make_unique<Program>();
  try {
    while (!check(Tok::Eof)) {
      if (!check(Tok::KwFn))
        fail("expected function definition", cur.loc);
      program->functions.push_back(parseFunction());
    }
  } catch (const ParseError &) {
    return nullptr;
  }
  return program;
}

std::unique_ptr<FnDecl> Parser::parseFunction() {
  SourceLoc loc = cur.loc;
  expect(Tok::KwFn, "'fn'");
  if (!check(Tok::Identifier))
    fail("expected function name", cur.loc);
  auto fn = std::make_unique<FnDecl>();
  fn->loc = loc;
  fn->name = cur.text;
  advance();

  expect(Tok::LParen, "'('");
  if (!check(Tok::RParen)) {
    do {
      Param p;
      p.loc = cur.loc;
      if (!check(Tok::Identifier))
        fail("expected parameter name", cur.loc);
      p.name = cur.text;
      advance();
      expect(Tok::Colon, "':'");
      p.type = parseType();
      fn->params.push_back(std::move(p));
    } while (accept(Tok::Comma));
  }
  expect(Tok::RParen, "')'");

  if (accept(Tok::Arrow))
    fn->returnType = parseType();
  else
    fn->returnType = Type::Void;

  fn->body = parseBlock();
  return fn;
}

Type Parser::parseType() {
  if (accept(Tok::KwInt))
    return Type::Int;
  if (accept(Tok::KwFloat))
    return Type::Float;
  if (accept(Tok::KwBool))
    return Type::Bool;
  fail("expected type ('int', 'float', or 'bool')", cur.loc);
}

Block Parser::parseBlock() {
  expect(Tok::LBrace, "'{'");
  Block block;
  while (!check(Tok::RBrace) && !check(Tok::Eof))
    block.stmts.push_back(parseStmt());
  expect(Tok::RBrace, "'}'");
  return block;
}

StmtPtr Parser::parseStmt() {
  switch (cur.kind) {
  case Tok::KwLet:
    return parseLetOrVar(false);
  case Tok::KwVar:
    return parseLetOrVar(true);
  case Tok::KwIf:
    return parseIf();
  case Tok::KwWhile:
    return parseWhile();
  case Tok::KwReturn:
    return parseReturn();
  default:
    break;
  }

  // Assignment or expression statement.
  if (check(Tok::Identifier)) {
    // Peek: an identifier followed by '=' is an assignment. We need lookahead,
    // so parse the identifier as an expression first and decide.
    SourceLoc loc = cur.loc;
    std::string name = cur.text;
    advance();
    if (check(Tok::Eq)) {
      advance();
      auto assign = std::make_unique<AssignStmt>(loc);
      assign->name = name;
      assign->value = parseExpr(0);
      expect(Tok::Semicolon, "';'");
      return assign;
    }
    // It was a plain expression starting with an identifier (var ref or call).
    ExprPtr lhs;
    if (check(Tok::LParen)) {
      auto call = std::make_unique<CallExpr>(loc, name);
      advance();
      if (!check(Tok::RParen)) {
        do {
          call->args.push_back(parseExpr(0));
        } while (accept(Tok::Comma));
      }
      expect(Tok::RParen, "')'");
      lhs = std::move(call);
    } else {
      lhs = std::make_unique<VarRefExpr>(loc, name);
    }
    // Continue parsing as an expression with this primary already consumed.
    // Re-enter precedence climbing manually with lhs.
    auto stmt = std::make_unique<ExprStmt>(loc);
    // For simplicity, only a bare primary expression statement is supported as
    // a statement-leading identifier expression; binary operator chains in a
    // statement position must be parenthesised. print(x); is the common case.
    stmt->expr = std::move(lhs);
    expect(Tok::Semicolon, "';'");
    return stmt;
  }

  SourceLoc loc = cur.loc;
  auto stmt = std::make_unique<ExprStmt>(loc);
  stmt->expr = parseExpr(0);
  expect(Tok::Semicolon, "';'");
  return stmt;
}

StmtPtr Parser::parseLetOrVar(bool isMutable) {
  SourceLoc loc = cur.loc;
  advance(); // 'let' or 'var'
  auto decl = std::make_unique<LetStmt>(loc, isMutable);
  if (!check(Tok::Identifier))
    fail("expected variable name", cur.loc);
  decl->name = cur.text;
  advance();
  if (accept(Tok::Colon)) {
    decl->declaredType = parseType();
    decl->hasDeclaredType = true;
  }
  expect(Tok::Eq, "'='");
  decl->init = parseExpr(0);
  expect(Tok::Semicolon, "';'");
  return decl;
}

StmtPtr Parser::parseIf() {
  SourceLoc loc = cur.loc;
  advance();
  auto stmt = std::make_unique<IfStmt>(loc);
  stmt->cond = parseExpr(0);
  stmt->thenBlock = parseBlock();
  if (accept(Tok::KwElse)) {
    stmt->hasElse = true;
    stmt->elseBlock = parseBlock();
  }
  return stmt;
}

StmtPtr Parser::parseWhile() {
  SourceLoc loc = cur.loc;
  advance();
  auto stmt = std::make_unique<WhileStmt>(loc);
  stmt->cond = parseExpr(0);
  stmt->body = parseBlock();
  return stmt;
}

StmtPtr Parser::parseReturn() {
  SourceLoc loc = cur.loc;
  advance();
  auto stmt = std::make_unique<ReturnStmt>(loc);
  if (!check(Tok::Semicolon)) {
    stmt->hasValue = true;
    stmt->value = parseExpr(0);
  }
  expect(Tok::Semicolon, "';'");
  return stmt;
}

namespace {
struct OpInfo {
  BinaryKind kind;
  int prec;
};

bool binaryOp(Tok tok, OpInfo &out) {
  switch (tok) {
  case Tok::PipePipe: out = {BinaryKind::Or, 1}; return true;
  case Tok::AmpAmp:   out = {BinaryKind::And, 2}; return true;
  case Tok::EqEq:     out = {BinaryKind::Eq, 3}; return true;
  case Tok::BangEq:   out = {BinaryKind::Ne, 3}; return true;
  case Tok::Lt:       out = {BinaryKind::Lt, 4}; return true;
  case Tok::Le:       out = {BinaryKind::Le, 4}; return true;
  case Tok::Gt:       out = {BinaryKind::Gt, 4}; return true;
  case Tok::Ge:       out = {BinaryKind::Ge, 4}; return true;
  case Tok::Plus:     out = {BinaryKind::Add, 5}; return true;
  case Tok::Minus:    out = {BinaryKind::Sub, 5}; return true;
  case Tok::Star:     out = {BinaryKind::Mul, 6}; return true;
  case Tok::Slash:    out = {BinaryKind::Div, 6}; return true;
  case Tok::Percent:  out = {BinaryKind::Mod, 6}; return true;
  default: return false;
  }
}
} // namespace

ExprPtr Parser::parseExpr(int minPrec) {
  ExprPtr lhs = parseUnary();
  for (;;) {
    OpInfo info;
    if (!binaryOp(cur.kind, info) || info.prec < minPrec)
      break;
    SourceLoc loc = cur.loc;
    advance();
    ExprPtr rhs = parseExpr(info.prec + 1);
    lhs = std::make_unique<BinaryExpr>(loc, info.kind, std::move(lhs),
                                       std::move(rhs));
  }
  return lhs;
}

ExprPtr Parser::parseUnary() {
  if (check(Tok::Minus)) {
    SourceLoc loc = cur.loc;
    advance();
    return std::make_unique<UnaryExpr>(loc, UnaryKind::Neg, parseUnary());
  }
  if (check(Tok::Bang)) {
    SourceLoc loc = cur.loc;
    advance();
    return std::make_unique<UnaryExpr>(loc, UnaryKind::Not, parseUnary());
  }
  return parsePrimary();
}

ExprPtr Parser::parsePrimary() {
  SourceLoc loc = cur.loc;
  switch (cur.kind) {
  case Tok::IntLiteral: {
    auto lit = std::make_unique<LiteralExpr>(loc, Type::Int);
    lit->intValue = cur.intValue;
    advance();
    return lit;
  }
  case Tok::FloatLiteral: {
    auto lit = std::make_unique<LiteralExpr>(loc, Type::Float);
    lit->floatValue = cur.floatValue;
    advance();
    return lit;
  }
  case Tok::KwTrue:
  case Tok::KwFalse: {
    auto lit = std::make_unique<LiteralExpr>(loc, Type::Bool);
    lit->boolValue = cur.kind == Tok::KwTrue;
    advance();
    return lit;
  }
  case Tok::LParen: {
    advance();
    ExprPtr inner = parseExpr(0);
    expect(Tok::RParen, "')'");
    return inner;
  }
  case Tok::Identifier: {
    std::string name = cur.text;
    advance();
    if (check(Tok::LParen)) {
      auto call = std::make_unique<CallExpr>(loc, name);
      advance();
      if (!check(Tok::RParen)) {
        do {
          call->args.push_back(parseExpr(0));
        } while (accept(Tok::Comma));
      }
      expect(Tok::RParen, "')'");
      return call;
    }
    return std::make_unique<VarRefExpr>(loc, name);
  }
  default:
    fail(std::string("expected an expression but found ") +
             tokenName(cur.kind),
         loc);
  }
}

} // namespace ignis
