#pragma once

#include "llvm/ADT/StringRef.h"
#include "llvm/Support/raw_ostream.h"
#include <memory>
#include <vector>
#include <string>
#include <optional>

namespace toy {

class LiteralExprAST;
class VariableExprAST;
class BinaryExprAST;
class CallExprAST;
class PrototypeAST;
class FunctionAST;
class VarDeclExprAST;
class ReturnExprAST;
class BlockExprAST;

/// Abstract Visitor base class.
class ASTVisitor {
public:
  virtual ~ASTVisitor() = default;
  
  virtual void visit(LiteralExprAST &node) = 0;
  virtual void visit(VariableExprAST &node) = 0;
  virtual void visit(BinaryExprAST &node) = 0;
  virtual void visit(CallExprAST &node) = 0;
  virtual void visit(PrototypeAST &node) = 0;
  virtual void visit(FunctionAST &node) = 0;
  virtual void visit(VarDeclExprAST &node) = 0;
  virtual void visit(ReturnExprAST &node) = 0;
  virtual void visit(BlockExprAST &node) = 0;
};

/// Base class for all expression nodes.
class ExprAST {
public:
  enum ExprKind {
    Expr_Literal,
    Expr_Variable,
    Expr_Binary,
    Expr_Call,
    Expr_VarDecl,
    Expr_Return,
    Expr_Block
  };

private:
  ExprKind kind_;

public:
  ExprAST(ExprKind kind) : kind_(kind) {}
  virtual ~ExprAST() = default;
  virtual void accept(ASTVisitor &visitor) = 0;
  
  ExprKind getKind() const { return kind_; }
};

/// Expression class for literals.
class LiteralExprAST : public ExprAST {
  std::vector<double> values_;
  std::vector<int64_t> dims_;
public:
  LiteralExprAST(std::vector<double> values, std::vector<int64_t> dims) 
    : ExprAST(Expr_Literal), values_(std::move(values)), dims_(std::move(dims)) {}

  LiteralExprAST(double val) : ExprAST(Expr_Literal), values_({val}), dims_() {}

  void accept(ASTVisitor &visitor) override { visitor.visit(*this); }
  
  const std::vector<double> &getValues() const { return values_; }
  const std::vector<int64_t> &getDims() const { return dims_; }
  
  static bool classof(const ExprAST *c) { return c->getKind() == Expr_Literal; }
};

using NumberExprAST = LiteralExprAST; 

class VariableExprAST : public ExprAST {
  std::string name_;
public:
  VariableExprAST(llvm::StringRef name) : ExprAST(Expr_Variable), name_(name) {}
  void accept(ASTVisitor &visitor) override { visitor.visit(*this); }
  llvm::StringRef getName() const { return name_; }
  
  static bool classof(const ExprAST *c) { return c->getKind() == Expr_Variable; }
};

class BinaryExprAST : public ExprAST {
  char op_;
  std::unique_ptr<ExprAST> lhs_, rhs_;
public:
  BinaryExprAST(char op, std::unique_ptr<ExprAST> lhs, std::unique_ptr<ExprAST> rhs)
      : ExprAST(Expr_Binary), op_(op), lhs_(std::move(lhs)), rhs_(std::move(rhs)) {}
      
  void accept(ASTVisitor &visitor) override { visitor.visit(*this); }
  
  char getOp() const { return op_; }
  ExprAST *getLHS() const { return lhs_.get(); }
  ExprAST *getRHS() const { return rhs_.get(); }

  static bool classof(const ExprAST *c) { return c->getKind() == Expr_Binary; }
};

class CallExprAST : public ExprAST {
  std::string callee_;
  std::vector<std::unique_ptr<ExprAST>> args_;
public:
  CallExprAST(llvm::StringRef callee, std::vector<std::unique_ptr<ExprAST>> args)
      : ExprAST(Expr_Call), callee_(callee), args_(std::move(args)) {}
      
  void accept(ASTVisitor &visitor) override { visitor.visit(*this); }
  
  llvm::StringRef getCallee() const { return callee_; }
  const std::vector<std::unique_ptr<ExprAST>> &getArgs() const { return args_; }

  static bool classof(const ExprAST *c) { return c->getKind() == Expr_Call; }
};

class VarDeclExprAST : public ExprAST {
  std::string name_;
  struct VarType {
      std::vector<int64_t> shape; 
  } type_; 
  std::unique_ptr<ExprAST> initVal_;
public:
  VarDeclExprAST(llvm::StringRef name, std::unique_ptr<ExprAST> initVal)
      : ExprAST(Expr_VarDecl), name_(name), initVal_(std::move(initVal)) {}

  void accept(ASTVisitor &visitor) override { visitor.visit(*this); }
  
  llvm::StringRef getName() const { return name_; }
  ExprAST *getInitVal() const { return initVal_.get(); }
  
  static bool classof(const ExprAST *c) { return c->getKind() == Expr_VarDecl; }
};

class ReturnExprAST : public ExprAST {
    std::unique_ptr<ExprAST> expr_;
public:
    ReturnExprAST(std::unique_ptr<ExprAST> expr) : ExprAST(Expr_Return), expr_(std::move(expr)) {}
    void accept(ASTVisitor &visitor) override { visitor.visit(*this); }
    ExprAST *getExpr() const { return expr_.get(); }
    
    static bool classof(const ExprAST *c) { return c->getKind() == Expr_Return; }
};

class BlockExprAST : public ExprAST {
    std::vector<std::unique_ptr<ExprAST>> exprs_;
public:
    BlockExprAST(std::vector<std::unique_ptr<ExprAST>> exprs) 
        : ExprAST(Expr_Block), exprs_(std::move(exprs)) {}
    
    void accept(ASTVisitor &visitor) override { visitor.visit(*this); }
    const std::vector<std::unique_ptr<ExprAST>> &getExprs() const { return exprs_; }
    
    static bool classof(const ExprAST *c) { return c->getKind() == Expr_Block; }
};

class PrototypeAST {
  std::string name_;
  std::vector<std::string> args_;
public:
  PrototypeAST(llvm::StringRef name, std::vector<std::string> args)
      : name_(name), args_(std::move(args)) {}
      
  void accept(ASTVisitor &visitor) { visitor.visit(*this); }
  
  llvm::StringRef getName() const { return name_; }
  const std::vector<std::string> &getArgs() const { return args_; }
};

class FunctionAST {
  std::unique_ptr<PrototypeAST> proto_;
  std::unique_ptr<BlockExprAST> body_; 
public:
  FunctionAST(std::unique_ptr<PrototypeAST> proto, std::unique_ptr<BlockExprAST> body)
      : proto_(std::move(proto)), body_(std::move(body)) {}
      
  void accept(ASTVisitor &visitor) { visitor.visit(*this); }
  
  PrototypeAST *getProto() const { return proto_.get(); }
  BlockExprAST *getBody() const { return body_.get(); }
};

class TranslationUnitAST {
  std::vector<std::unique_ptr<FunctionAST>> functions_;
  std::vector<std::unique_ptr<PrototypeAST>> prototypes_;
public:
  TranslationUnitAST(std::vector<std::unique_ptr<FunctionAST>> functions, std::vector<std::unique_ptr<PrototypeAST>> prototypes)
      : functions_(std::move(functions)), prototypes_(std::move(prototypes)) {}

  const std::vector<std::unique_ptr<FunctionAST>> &getFunctions() const { return functions_; }
  const std::vector<std::unique_ptr<PrototypeAST>> &getPrototypes() const { return prototypes_; }
};

} // namespace toy
