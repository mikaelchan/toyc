#pragma once

#include "toyc/AST.h"
#include "toyc/TokenStream.h"
#include "llvm/Support/raw_ostream.h"
#include <map>
#include <memory>

namespace toy {

class Parser {
public:
  explicit Parser(TokenStream &stream) : stream(stream) {}

  std::unique_ptr<TranslationUnitAST> parse();

private:
  TokenStream &stream;

  bool check(TokenKind kind);
  bool match(TokenKind kind);
  Token consume(TokenKind kind, const char *error);

  bool isAtEnd() { return stream.current().kind == TokenKind::eof; }

  int getBinOpPrecedence();

  std::unique_ptr<ExprAST> parseExpression();
  std::unique_ptr<FunctionAST> parseDefinition();
  // parseTopLevelExpr will return FunctionAST (anonymous) containing a Block
  std::unique_ptr<FunctionAST> parseTopLevelExpr();
  std::unique_ptr<ExprAST> parseLiteral(); // Replaces parseNumberExpr
  std::unique_ptr<ExprAST> parseParenExpr();
  std::unique_ptr<ExprAST> parseIdentifierExpr();
  std::unique_ptr<ExprAST> parsePrimary();
  std::unique_ptr<ExprAST> parseBinOpRHS(int exprPrec, std::unique_ptr<ExprAST> lhs);
  
  std::unique_ptr<VarDeclExprAST> parseDeclaration(); // var ...
  std::unique_ptr<BlockExprAST> parseBlock();         // { ... }
  
  std::unique_ptr<PrototypeAST> parsePrototype();
  
  void logError(const char *str) {
    int line, col;
    Lexer::getLineCol(stream.getBuffer(), stream.current().text.begin(), line, col);
    llvm::errs() << "Error: " << str << " at line " << line << ", col " << col << "\n";
  }
  
  std::unique_ptr<ExprAST> logErrorExpr(const char *str) {
    logError(str);
    return nullptr;
  }
  
  std::unique_ptr<PrototypeAST> logErrorP(const char *str) {
    logError(str);
    return nullptr;
  }
};

} // namespace toy
