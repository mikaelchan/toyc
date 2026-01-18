#include "toyc/Parser.h"
#include "toyc/Token.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/Support/Casting.h"

namespace toy {

bool Parser::check(TokenKind kind) {
  return stream.current().kind == kind;
}

bool Parser::match(TokenKind kind) {
    if (check(kind)) {
        stream.advance();
        return true;
    }
    return false;
}

Token Parser::consume(TokenKind kind, const char *error) {
    if (check(kind)) {
        Token t = stream.current();
        stream.advance();
        return t;
    }
    logError(error);
    return Token{TokenKind::unknown, llvm::StringRef()}; 
}

std::unique_ptr<TranslationUnitAST> Parser::parse() {
  std::vector<std::unique_ptr<FunctionAST>> functions;
  std::vector<std::unique_ptr<PrototypeAST>> prototypes;

  while (!isAtEnd()) {
      if (match(TokenKind::semicolon)) {
          continue;
      }
      
      if (match(TokenKind::def)){
        if (auto fn = parseDefinition()) {
          functions.push_back(std::move(fn));
        }
        continue;
      }
      if (match(TokenKind::extern_kw)){
        if (auto proto = parsePrototype()) {
          prototypes.push_back(std::move(proto));
        }
        continue;
      }
      if (auto fn = parseTopLevelExpr()) {
        functions.push_back(std::move(fn));
      }
  }
  return std::make_unique<TranslationUnitAST>(std::move(functions), std::move(prototypes));
}

int Parser::getBinOpPrecedence() {
  if (stream.current().kind != TokenKind::unknown)
    return -1;
  
  if (stream.current().text.size() != 1) return -1;
  char op = stream.current().text[0];

  static const std::map<char, int> Precedence = {
      {'=', 2}, 
      {'<', 10},
      {'+', 20},
      {'-', 20},
      {'*', 40}
  };
  
  auto it = Precedence.find(op);
  if (it == Precedence.end()) return -1;
  return it->second;
}

std::unique_ptr<ExprAST> Parser::parseLiteral() {
  if (stream.current().kind == TokenKind::number) {
      double val = 0;
      if (stream.current().text.getAsDouble(val)) {
        return logErrorExpr("Invalid number format");
      }
      stream.advance();
      return std::make_unique<LiteralExprAST>(val);
  }
  
  if (match(TokenKind::l_square)) {
      std::vector<std::unique_ptr<ExprAST>> elements;
      while(!isAtEnd() && !check(TokenKind::r_square)) {
          auto elt = parseLiteral(); 
          if (!elt) return nullptr;
          elements.push_back(std::move(elt));
              
          match(TokenKind::comma);
      }
      if (!match(TokenKind::r_square)) return logErrorExpr("Unexpected end of file");

      // Flatten logic remains same
      if (elements.empty()) return std::make_unique<LiteralExprAST>(std::vector<double>{}, std::vector<int64_t>{0});
      
      ExprAST *firstExpr = elements[0].get();
      if (!llvm::isa<LiteralExprAST>(firstExpr)) return logErrorExpr("Expected literal in array");
      auto *first = llvm::cast<LiteralExprAST>(firstExpr);
      
      std::vector<int64_t> elementDims = first->getDims();
      std::vector<double> allValues = first->getValues();
      
      for (size_t i = 1; i < elements.size(); ++i) {
          ExprAST *currExpr = elements[i].get();
          if (!llvm::isa<LiteralExprAST>(currExpr)) return logErrorExpr("Expected literal in array");
          auto *curr = llvm::cast<LiteralExprAST>(currExpr);

          if (curr->getDims() != elementDims) return logErrorExpr("Dimension mismatch in tensor literal");
          
          auto &vals = curr->getValues();
          allValues.insert(allValues.end(), vals.begin(), vals.end());
      }
      
      std::vector<int64_t> resultDims;
      resultDims.push_back(elements.size());
      resultDims.insert(resultDims.end(), elementDims.begin(), elementDims.end());
      
      return std::make_unique<LiteralExprAST>(std::move(allValues), std::move(resultDims));
  }
  
  return logErrorExpr("Expected number of '[' for literal");
}

std::unique_ptr<ExprAST> Parser::parseIdentifierExpr() {
  std::string idName = consume(TokenKind::identifier, "Expected identifier").text.str();
  if (!match(TokenKind::l_paren))
    return std::make_unique<VariableExprAST>(idName);

  // Call AST
  std::vector<std::unique_ptr<ExprAST>> args;
  while (!isAtEnd() && !check(TokenKind::r_paren)) {
    auto arg = parseExpression();
    if (!arg) return nullptr;
    args.push_back(std::move(arg));

    match(TokenKind::comma);
  }
  if (!match(TokenKind::r_paren)) return logErrorExpr("Expected ')'");
  return std::make_unique<CallExprAST>(idName, std::move(args));
}

std::unique_ptr<ExprAST> Parser::parsePrimary() {
  switch (stream.current().kind) {
  default:
    return logErrorExpr("unknown token when expecting an expression");
  case TokenKind::identifier:
    return parseIdentifierExpr();
  case TokenKind::number:
    return parseLiteral(); 
  case TokenKind::l_square:
    return parseLiteral(); 
  case TokenKind::l_paren:
    return parseParenExpr();
  }
}

std::unique_ptr<ExprAST> Parser::parseExpression() {
  auto lhs = parsePrimary();
  if (!lhs) return nullptr;
  return parseBinOpRHS(0, std::move(lhs));
}

std::unique_ptr<ExprAST> Parser::parseBinOpRHS(int exprPrec, std::unique_ptr<ExprAST> lhs) {
  while (true) {
    int tokPrec = getBinOpPrecedence();
    if (tokPrec < exprPrec) return lhs;

    char binOp = stream.current().text[0]; 
    stream.advance();

    auto rhs = parsePrimary();
    if (!rhs) return nullptr;

    int nextPrec = getBinOpPrecedence();
    if (tokPrec < nextPrec) {
      rhs = parseBinOpRHS(tokPrec + 1, std::move(rhs));
      if (!rhs) return nullptr;
    }
    lhs = std::make_unique<BinaryExprAST>(binOp, std::move(lhs), std::move(rhs));
  }
}

std::unique_ptr<BlockExprAST> Parser::parseBlock() {
    if (consume(TokenKind::l_brace, "Expected {").kind == TokenKind::unknown)
        return nullptr;

    std::vector<std::unique_ptr<ExprAST>> exprs;
    while (!isAtEnd() && !check(TokenKind::r_brace)) {
      if (match(TokenKind::semicolon)) continue;

      if (match(TokenKind::var_kw)) {
        auto decl = parseDeclaration();
        if (!decl) return nullptr;
        exprs.push_back(std::move(decl));
        continue;
      }

      if (match(TokenKind::return_kw)) {
        auto expr = parseExpression();
        if (!expr) return nullptr;
        exprs.push_back(std::make_unique<ReturnExprAST>(std::move(expr)));
        continue;
      }

      auto expr = parseExpression();
      if (!expr) return nullptr;
      exprs.push_back(std::move(expr));
    }
    
    if (!match(TokenKind::r_brace)) {
        logError("Expected }");
        return nullptr;
    }
    
    return std::make_unique<BlockExprAST>(std::move(exprs));
}

std::unique_ptr<VarDeclExprAST> Parser::parseDeclaration() {
    std::string name = consume(TokenKind::identifier, "Expected identifier name in declaration").text.str();
    if (consume(TokenKind::equal, "Expected =").kind == TokenKind::unknown) return nullptr;
    auto init = parseExpression();
    if (!init) return nullptr;
    return std::make_unique<VarDeclExprAST>(name, std::move(init));
}

std::unique_ptr<PrototypeAST> Parser::parsePrototype() {
  std::string fnName = consume(TokenKind::identifier, "Expected function name in prototype").text.str(); 
  if (consume(TokenKind::l_paren, "Expected (").kind == TokenKind::unknown) return nullptr;
  std::vector<std::string> argNames;
  while (!isAtEnd() && !check(TokenKind::r_paren)) {
    argNames.push_back(consume(TokenKind::identifier, "Expected identifier").text.str()); 
    match(TokenKind::comma);
  }

  if (!match(TokenKind::r_paren)) return logErrorP("Expected ) in prototype");

  return std::make_unique<PrototypeAST>(fnName, std::move(argNames));
}

std::unique_ptr<FunctionAST> Parser::parseDefinition() {
  auto proto = parsePrototype();
  if (!proto) return nullptr;

  auto block = parseBlock();
  if (!block) return nullptr;
  
  return std::make_unique<FunctionAST>(std::move(proto), std::move(block));
}

std::unique_ptr<FunctionAST> Parser::parseTopLevelExpr() {
  if (auto e = parseExpression()) {
    auto proto = std::make_unique<PrototypeAST>("__anon_expr", std::vector<std::string>());
    std::vector<std::unique_ptr<ExprAST>> exprs;
    exprs.push_back(std::move(e));
    auto block = std::make_unique<BlockExprAST>(std::move(exprs));
    
    return std::make_unique<FunctionAST>(std::move(proto), std::move(block));
  }
  return nullptr;
}

std::unique_ptr<ExprAST> Parser::parseParenExpr() {
  consume(TokenKind::l_paren, "Expected (");
  auto expr = parseExpression();
  if (!expr) return nullptr;
  if (consume(TokenKind::r_paren, "Expected )").kind == TokenKind::unknown) return nullptr;
  return expr;
}

} // namespace toy
