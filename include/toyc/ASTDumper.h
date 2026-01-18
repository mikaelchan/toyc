#pragma once

#include "toyc/AST.h"
#include "llvm/Support/raw_ostream.h"

namespace toy {

class ASTDumper : public ASTVisitor {
  int indentLevel_ = 0;
  
  void indent() {
      llvm::outs().indent(indentLevel_ * 2);
  }
  
public:
  void visit(LiteralExprAST &node) override;
  void visit(VariableExprAST &node) override;
  void visit(BinaryExprAST &node) override;
  void visit(CallExprAST &node) override;
  void visit(PrototypeAST &node) override;
  void visit(FunctionAST &node) override;
  void visit(VarDeclExprAST &node) override;
  void visit(ReturnExprAST &node) override;
  void visit(BlockExprAST &node) override;
};

} // namespace toy
