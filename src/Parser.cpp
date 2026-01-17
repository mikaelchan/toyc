#include "Parser.h"
#include "llvm/ADT/STLExtras.h"
#include "llvm/Support/raw_ostream.h"

using namespace toy;

// Get the precedence of the pending binary operator token.
int Parser::getTokPrecedence() {
  if (!isascii(curToken))
    return -1;

  int TokPrec = binopPrecedence[curToken];
  if (TokPrec <= 0)
    return -1;
  return TokPrec;
}

/// numberexpr ::= number
std::unique_ptr<ExprAST> Parser::parseNumberExpr() {
  auto Result = std::make_unique<NumberExprAST>(lexer.getValue());
  getNextToken(); // consume the number
  return std::move(Result);
}

/// parenexpr ::= '(' expression ')'
std::unique_ptr<ExprAST> Parser::parseParenExpr() {
  getNextToken(); // eat (.
  auto V = parseExpression();
  if (!V)
    return nullptr;

  if (curToken != ')')
    return parseError("expected ')'");
  getNextToken(); // eat ).
  return V;
}

/// identifierexpr
///   ::= identifier
///   ::= identifier '(' expression* ')'
std::unique_ptr<ExprAST> Parser::parseIdentifierExpr() {
  std::string IdName = std::string(lexer.getId());
  getNextToken(); // eat identifier.

  if (curToken != '(') // Simple variable ref.
    return std::make_unique<VariableExprAST>(IdName);

  // Call.
  getNextToken(); // eat (
  std::vector<std::unique_ptr<ExprAST>> Args;
  if (curToken != ')') {
    while (true) {
      if (auto Arg = parseExpression())
        Args.push_back(std::move(Arg));
      else
        return nullptr;

      if (curToken == ')')
        break;

      if (curToken != ',')
        return parseError("Expected ')' or ',' in argument list");
      getNextToken();
    }
  }

  getNextToken(); // Eat the ')'.
  return std::make_unique<CallExprAST>(IdName, std::move(Args));
}

/// literalexpr ::= '[' expr (',' expr)* ']'
std::unique_ptr<ExprAST> Parser::parseLiteralExpr() {
  getNextToken(); // eat [

  std::vector<std::unique_ptr<ExprAST>> Values;
  while (true) {
    if (auto Val = parseExpression())
      Values.push_back(std::move(Val));
    else
      return nullptr;

    if (curToken == ']')
      break;

    if (curToken != ',')
      return parseError("Expected ']' or ',' in tensor literal");
    getNextToken();
  }
  getNextToken(); // eat ]

  // Simple 1D shape deduction used for now in Parser
  std::vector<int64_t> Dims = {static_cast<int64_t>(Values.size())};
  return std::make_unique<LiteralExprAST>(std::move(Values), std::move(Dims));
}

/// primary
///   ::= identifierexpr
///   ::= numberexpr
///   ::= parenexpr
///   ::= literalexpr
std::unique_ptr<ExprAST> Parser::parsePrimary() {
  switch (curToken) {
  default:
    return parseError("unknown token when expecting an expression");
  case tok_identifier:
    return parseIdentifierExpr();
  case tok_number:
    return parseNumberExpr();
  case '(':
    return parseParenExpr();
  case '[':
    return parseLiteralExpr();
  case tok_print:
    getNextToken(); // eat print
    if (curToken != '(')
      return parseError("Expected '(' after print");
    return std::make_unique<PrintExprAST>(
        parseParenExpr()); // parseParenExpr consumes ( and )
  case ';':                // ignore empty statement
    return nullptr;
  }
}

/// binoprhs
///   ::= ('+' primary)*
std::unique_ptr<ExprAST> Parser::parseBinOpRHS(int ExprPrec,
                                               std::unique_ptr<ExprAST> LHS) {
  while (true) {
    int TokPrec = getTokPrecedence();

    if (TokPrec < ExprPrec)
      return LHS;

    int BinOp = curToken;
    getNextToken(); // eat binop

    auto RHS = parsePrimary();
    if (!RHS)
      return nullptr;

    int NextPrec = getTokPrecedence();
    if (TokPrec < NextPrec) {
      RHS = parseBinOpRHS(TokPrec + 1, std::move(RHS));
      if (!RHS)
        return nullptr;
    }

    LHS =
        std::make_unique<BinaryExprAST>(BinOp, std::move(LHS), std::move(RHS));
  }
}

/// expression
///   ::= primary binoprhs
///   ::= return expr
///   ::= print(expr)  <-- treated as builtin or generic expr?
/// We handle keywords effectively as expressions or statements.
std::unique_ptr<ExprAST> Parser::parseExpression() {
  if (curToken == tok_return) {
    return parseReturn();
  }
  // var decl handled in parseBlock/parseVarDecl

  auto LHS = parsePrimary();
  if (!LHS) {
    return nullptr;
  }

  return parseBinOpRHS(0, std::move(LHS));
}

std::unique_ptr<ExprAST> Parser::parseReturn() {
  getNextToken(); // eat return
  auto E = parseExpression();
  // ReturnExprAST IS defined in AST.h now.
  return std::make_unique<ReturnExprAST>(std::move(E));
}

std::unique_ptr<ExprAST> Parser::parseVarDecl() {
  getNextToken(); // eat var

  if (curToken != tok_identifier)
    return parseError("Expected identifier after var");

  std::string Name(lexer.getId());
  getNextToken(); // eat name

  std::unique_ptr<ExprAST> InitVal;
  if (curToken == '=') {
    getNextToken(); // eat =
    InitVal = parseExpression();
  }

  // Semicolon consumption?
  // Let's assume statements in block end with ;?
  return std::make_unique<VarDeclExprAST>(Name, std::move(InitVal));
}

/// block ::= { expression* }
std::unique_ptr<ExprAST> Parser::parseBlock() {
  if (curToken != '{')
    return parseError("Expected '{'");
  getNextToken(); // eat {

  std::vector<std::unique_ptr<ExprAST>> Exprs;
  while (curToken != '}' && curToken != tok_eof) {
    if (curToken == ';') {
      getNextToken();
      continue;
    }

    if (curToken == tok_var) {
      if (auto E = parseVarDecl())
        Exprs.push_back(std::move(E));
      else
        getNextToken(); // Recover
    } else {
      if (auto E = parseExpression())
        Exprs.push_back(std::move(E));
      else
        getNextToken(); // Recover
    }

    // Optional semicolon
    if (curToken == ';')
      getNextToken();
  }

  if (curToken != '}')
    return parseError("Expected '}'");
  getNextToken(); // eat }

  return std::make_unique<BlockExprAST>(std::move(Exprs));
}

/// prototype
///   ::= id '(' id* ')'
std::unique_ptr<PrototypeAST> Parser::parsePrototype() {
  if (curToken != tok_identifier)
    return parsePrototypeError("Expected function name in prototype");

  std::string FnName(lexer.getId());
  getNextToken();

  if (curToken != '(')
    return parsePrototypeError("Expected '(' in prototype");

  std::vector<std::string> ArgNames;
  while (getNextToken() == tok_identifier)
    ArgNames.push_back(std::string(lexer.getId()));

  if (curToken != ')')
    return parsePrototypeError("Expected ')' in prototype");

  getNextToken(); // eat ')'.

  return std::make_unique<PrototypeAST>(FnName, std::move(ArgNames));
}

/// definition ::= 'def' prototype block
std::unique_ptr<FunctionAST> Parser::parseDefinition() {
  getNextToken(); // eat def.
  auto Proto = parsePrototype();
  if (!Proto)
    return nullptr;

  if (auto E = parseBlock())
    return std::make_unique<FunctionAST>(std::move(Proto), std::move(E));
  return nullptr;
}

std::unique_ptr<ModuleAST> Parser::parseModule() {
  std::vector<std::unique_ptr<FunctionAST>> Functions;
  while (curToken != tok_eof) {
    if (curToken == tok_def) {
      if (auto Fn = parseDefinition()) {
        Functions.push_back(std::move(Fn));
      } else {
        // skip token to recover
        getNextToken();
      }
    } else {
      // skip
      getNextToken();
    }
  }
  return std::make_unique<ModuleAST>(std::move(Functions));
}
