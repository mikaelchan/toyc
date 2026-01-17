#ifndef TOYC_AST_H
#define TOYC_AST_H

#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/Support/Casting.h"
#include "llvm/Support/raw_ostream.h" // Required for llvm::errs()
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace toy {

/// Base class for all expression nodes.
class ExprAST {
public:
  virtual ~ExprAST() = default;

  /// Discriminator for LLVM-style RTTI (dyn_cast etc.)
  enum ExprKind {
    EK_Number,
    EK_Variable,
    EK_Binary,
    EK_Call,
    EK_Literal, // For Tensor literals
    EK_Print,   // Builtin print
    EK_Return,  // Return statement
    EK_VarDecl, // Variable declaration
    EK_Block    // Block of expressions
  };

private:
  const ExprKind Kind;

public:
  ExprKind getKind() const { return Kind; }

  ExprAST(ExprKind Kind) : Kind(Kind) {}

  virtual void dump() { llvm::errs() << "<ExprAST>\n"; }
};

/// Expression class for numeric literals like "1.0".
class NumberExprAST : public ExprAST {
  double Val;

public:
  NumberExprAST(double Val) : ExprAST(EK_Number), Val(Val) {}

  double getValue() const { return Val; }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Number; }

  void dump() override { llvm::errs() << "Number: " << Val << "\n"; }
};

/// Expression class for referencing a variable, like "a".
class VariableExprAST : public ExprAST {
  std::string Name;

public:
  VariableExprAST(llvm::StringRef Name) : ExprAST(EK_Variable), Name(Name) {}

  llvm::StringRef getName() const { return Name; }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Variable; }

  void dump() override { llvm::errs() << "Var: " << Name << "\n"; }
};

/// Expression class for a binary operator.
class BinaryExprAST : public ExprAST {
  char Op;
  std::unique_ptr<ExprAST> LHS, RHS;

public:
  BinaryExprAST(char Op, std::unique_ptr<ExprAST> LHS,
                std::unique_ptr<ExprAST> RHS)
      : ExprAST(EK_Binary), Op(Op), LHS(std::move(LHS)), RHS(std::move(RHS)) {}

  char getOp() const { return Op; }
  ExprAST *getLHS() const { return LHS.get(); }
  ExprAST *getRHS() const { return RHS.get(); }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Binary; }

  void dump() override {
    llvm::errs() << "Binary: " << Op << "\n";
    if (LHS)
      LHS->dump();
    if (RHS)
      RHS->dump();
  }
};

/// Expression class for function calls.
class CallExprAST : public ExprAST {
  std::string Callee;
  std::vector<std::unique_ptr<ExprAST>> Args;

public:
  CallExprAST(llvm::StringRef Callee,
              std::vector<std::unique_ptr<ExprAST>> Args)
      : ExprAST(EK_Call), Callee(Callee), Args(std::move(Args)) {}

  llvm::StringRef getCallee() const { return Callee; }
  llvm::ArrayRef<std::unique_ptr<ExprAST>> getArgs() const { return Args; }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Call; }

  void dump() override {
    llvm::errs() << "Call: " << Callee << "\n";
    for (auto &Arg : Args)
      Arg->dump();
  }
};

/// Expression class for builtin print.
class PrintExprAST : public ExprAST {
  std::unique_ptr<ExprAST> Arg;

public:
  PrintExprAST(std::unique_ptr<ExprAST> Arg)
      : ExprAST(EK_Print), Arg(std::move(Arg)) {}

  ExprAST *getArg() const { return Arg.get(); }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Print; }

  void dump() override {
    llvm::errs() << "Print:\n";
    if (Arg)
      Arg->dump();
  }
};

/// Expression class for return.
class ReturnExprAST : public ExprAST {
  std::unique_ptr<ExprAST> Arg;

public:
  ReturnExprAST(std::unique_ptr<ExprAST> Arg)
      : ExprAST(EK_Return), Arg(std::move(Arg)) {}

  ExprAST *getArg() const { return Arg.get(); }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Return; }

  void dump() override {
    llvm::errs() << "Return:\n";
    if (Arg)
      Arg->dump();
  }
};

/// Prototype for a function, which captures its name, and its argument names.
class PrototypeAST {
  std::string Name;
  std::vector<std::string> Args;

public:
  PrototypeAST(llvm::StringRef Name, std::vector<std::string> Args)
      : Name(Name), Args(std::move(Args)) {}

  llvm::StringRef getName() const { return Name; }
  const std::vector<std::string> &getArgs() const { return Args; }
};

/// This class represents a function definition itself.
class FunctionAST {
  std::unique_ptr<PrototypeAST> Proto;
  std::unique_ptr<ExprAST> Body; // Representing the block

public:
  FunctionAST(std::unique_ptr<PrototypeAST> Proto,
              std::unique_ptr<ExprAST> Body)
      : Proto(std::move(Proto)), Body(std::move(Body)) {}

  PrototypeAST *getProto() const { return Proto.get(); }
  ExprAST *getBody() const { return Body.get(); }

  void dump() {
    llvm::errs() << "Function: " << Proto->getName() << "\n";
    if (Body)
      Body->dump();
  }
};

/// BlockExprAST - Expression class for a list of expressions.
class BlockExprAST : public ExprAST {
  std::vector<std::unique_ptr<ExprAST>> Exprs;

public:
  BlockExprAST(std::vector<std::unique_ptr<ExprAST>> Exprs)
      : ExprAST(EK_Block), Exprs(std::move(Exprs)) {}

  llvm::ArrayRef<std::unique_ptr<ExprAST>> getExpressions() const {
    return Exprs;
  }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Block; }

  void dump() override {
    llvm::errs() << "Block:\n";
    for (auto &E : Exprs)
      E->dump();
  }
};

/// LiteralExprAST - Expression class for a literal array, e.g. [1, 2, 3]
class LiteralExprAST : public ExprAST {
  std::vector<std::unique_ptr<ExprAST>> Values;
  std::vector<int64_t> Dims; // Shape

public:
  LiteralExprAST(std::vector<std::unique_ptr<ExprAST>> Values,
                 std::vector<int64_t> Dims)
      : ExprAST(EK_Literal), Values(std::move(Values)), Dims(std::move(Dims)) {}

  llvm::ArrayRef<std::unique_ptr<ExprAST>> getValues() const { return Values; }
  const std::vector<int64_t> &getDims() const { return Dims; }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_Literal; }

  void dump() override {
    llvm::errs() << "Literal: [";
    bool first = true;
    for (auto &V : Values) {
      if (!first)
        llvm::errs() << ", ";
      first = false;
      V->dump();
    }
    llvm::errs() << "] (Shape: ";
    for (auto d : Dims)
      llvm::errs() << d << " ";
    llvm::errs() << ")\n";
  }
};

/// VarDeclExprAST - Expression class for variable declaration: var a = <expr>
class VarDeclExprAST : public ExprAST {
  std::string Name;
  std::unique_ptr<ExprAST> InitVal;
  // Type info could go here too
public:
  VarDeclExprAST(llvm::StringRef Name, std::unique_ptr<ExprAST> InitVal)
      : ExprAST(EK_VarDecl), Name(Name), InitVal(std::move(InitVal)) {}

  llvm::StringRef getName() const { return Name; }
  ExprAST *getInitVal() const { return InitVal.get(); }

  static bool classof(const ExprAST *E) { return E->getKind() == EK_VarDecl; }

  void dump() override {
    llvm::errs() << "VarDecl: " << Name << "\n";
    if (InitVal)
      InitVal->dump();
  }
};

/// ModuleAST - Top level holder for a list of functions.
class ModuleAST {
  std::vector<std::unique_ptr<FunctionAST>> Functions;

public:
  ModuleAST(std::vector<std::unique_ptr<FunctionAST>> Functions)
      : Functions(std::move(Functions)) {}

  auto begin() { return Functions.begin(); }
  auto end() { return Functions.end(); }

  void dump() {
    llvm::errs() << "Module:\n";
    for (auto &F : Functions)
      F->dump();
  }
};

} // namespace toy

#endif // TOYC_AST_H
