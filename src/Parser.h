#ifndef TOYC_PARSER_H
#define TOYC_PARSER_H

#include "AST.h"
#include "Lexer.h"
#include <map>

namespace toy {

class Parser {
  Lexer &lexer;
  int curToken;
  
  // Precedence for binary operators
  std::map<char, int> binopPrecedence;

  int getNextToken() { return curToken = lexer.getToken(); }

  std::unique_ptr<ExprAST> parseError(const char *Str) {
    fprintf(stderr, "Error: %s\n", Str);
    return nullptr;
  }
  
  std::unique_ptr<PrototypeAST> parsePrototypeError(const char *Str) {
    parseError(Str);
    return nullptr;
  }

public:
  Parser(Lexer &lexer) : lexer(lexer) {
     // Install standard binary operators.
     // 1 is lowest precedence.
     binopPrecedence['<'] = 10;
     binopPrecedence['+'] = 20;
     binopPrecedence['-'] = 20;
     binopPrecedence['*'] = 40;
     
     // Prime the lexer
     getNextToken();
  }

  /// Get the AST for the entire module
  std::unique_ptr<ModuleAST> parseModule();

private:
  int getTokPrecedence();

  std::unique_ptr<ExprAST> parseExpression();
  std::unique_ptr<ExprAST> parsePrimary();
  std::unique_ptr<ExprAST> parseNumberExpr();
  std::unique_ptr<ExprAST> parseParenExpr();
  std::unique_ptr<ExprAST> parseIdentifierExpr();
  std::unique_ptr<ExprAST> parseBinOpRHS(int ExprPrec, std::unique_ptr<ExprAST> LHS);
  std::unique_ptr<ExprAST> parseLiteralExpr();
  std::unique_ptr<ExprAST> parseVarDecl();
  std::unique_ptr<ExprAST> parseReturn();
  std::unique_ptr<ExprAST> parseBlock();
  
  std::unique_ptr<PrototypeAST> parsePrototype();
  std::unique_ptr<FunctionAST> parseDefinition();
};

} // namespace toy

#endif // TOYC_PARSER_H
