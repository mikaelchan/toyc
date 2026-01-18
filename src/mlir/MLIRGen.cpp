
#include "toyc/MLIRGen.h"
#include "toyc/AST.h"
#include "toyc/Dialect/ToyDialect.h"

#include "mlir/IR/Attributes.h"
#include "mlir/IR/Builders.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/BuiltinTypes.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/Verifier.h"

#include "llvm/ADT/ScopedHashTable.h"
#include "llvm/Support/raw_ostream.h"

using namespace mlir;
using namespace toy;

namespace {

/// Implementation of a simple MLIR emission from the Toy AST.
class MLIRGenImpl : public ASTVisitor {
public:
  MLIRGenImpl(mlir::MLIRContext &context) : builder(&context) {}

  /// Public API: Convert the AST for a Toy module (source file) to an MLIR
  /// Module operation.
  mlir::OwningOpRef<mlir::ModuleOp> mlirGen(TranslationUnitAST &moduleAST) {
    // We create an empty MLIR module and codegen functions one by one and
    // add them to the module.
    theModule = mlir::ModuleOp::create(builder.getUnknownLoc());
    builder.setInsertionPointToStart(theModule->getBody());

    for (auto &f : moduleAST.getFunctions()) {
      builder.setInsertionPointToEnd(theModule->getBody());
      f->accept(*this);
    }
    
    if (failed(mlir::verify(*theModule))) {
      theModule->emitError("module verification error");
      return nullptr;
    }

    return std::move(theModule);
  }

private:
  mlir::OwningOpRef<mlir::ModuleOp> theModule;
  mlir::OpBuilder builder;
  llvm::ScopedHashTable<StringRef, mlir::Value> symbolTable;

  mlir::Location loc(ExprAST &node) { return builder.getUnknownLoc(); }
  mlir::Location loc(FunctionAST &node) { return builder.getUnknownLoc(); }
  mlir::Location loc(VarDeclExprAST &node) { return builder.getUnknownLoc(); }
  mlir::Location loc(VariableExprAST &node) { return builder.getUnknownLoc(); }
  mlir::Location loc(BinaryExprAST &node) { return builder.getUnknownLoc(); }
  mlir::Location loc(CallExprAST &node) { return builder.getUnknownLoc(); }

  LogicalResult declare(llvm::StringRef var, mlir::Value value) {
    if (symbolTable.count(var))
      return failure();
    symbolTable.insert(var, value);
    return success();
  }

  mlir::Value value;

  void visit(LiteralExprAST &node) override {
      auto type = getType(node.getDims());
      auto dataAttribute = mlir::DenseElementsAttr::get(type, llvm::ArrayRef(node.getValues()));
      mlir::OperationState state(loc(node), ConstantOp::getOperationName());
      state.addAttribute("value", dataAttribute);
      state.addTypes(type);
      value = builder.create(state)->getResult(0);
  }

  void visit(VariableExprAST &node) override {
      if (auto variable = symbolTable.lookup(node.getName())) {
          value = variable;
          return;
      }
      emitError(loc(node), "error: unknown variable '" + node.getName() + "'");
      value = nullptr;
  }

  void visit(BinaryExprAST &node) override {
      node.getLHS()->accept(*this);
      mlir::Value lhs = value;
      if (!lhs) return;
      
      node.getRHS()->accept(*this);
      mlir::Value rhs = value;
      if (!rhs) return;
      
      auto location = loc(node);
      switch(node.getOp()) {
          case '+': {
              mlir::OperationState state(location, AddOp::getOperationName());
              state.addTypes(lhs.getType());
              state.addOperands({lhs, rhs});
              value = builder.create(state)->getResult(0);
              break;
          }
          case '*': {
              mlir::OperationState state(location, MulOp::getOperationName());
              state.addTypes(lhs.getType());
              state.addOperands({lhs, rhs});
              value = builder.create(state)->getResult(0);
              break;
          }
          default:
              emitError(location, "error: invalid binary operator '" + llvm::Twine(node.getOp()) + "'");
              value = nullptr;
              return;
      }
  }

  void visit(CallExprAST &node) override {
      llvm::StringRef callee = node.getCallee();
      auto location = loc(node);
      std::vector<mlir::Value> operands;
      for (auto &arg : node.getArgs()) {
          arg->accept(*this);
          if (!value) return;
          operands.push_back(value);
      }

      if (callee == "print") {
          if (operands.size() != 1) {
              emitError(location, "error: incorrect number of arguments for print");
              value = nullptr;
              return;
          }
          mlir::OperationState state(location, PrintOp::getOperationName());
          state.addOperands(operands[0]);
          builder.create(state);
          value = nullptr; 
          return;
      }
      
      if (callee == "transpose") {
          if (operands.size() != 1) {
              emitError(location, "error: incorrect number of arguments for transpose");
              value = nullptr;
              return;
          }
          mlir::OperationState state(location, TransposeOp::getOperationName());
          state.addOperands(operands[0]);
          state.addTypes(getType({}));
          value = builder.create(state)->getResult(0);
          return;
      }

      mlir::OperationState state(location, GenericCallOp::getOperationName());
      state.addAttribute("callee", mlir::SymbolRefAttr::get(builder.getContext(), callee));
      state.addOperands(operands);
      state.addTypes(getType({}));
      value = builder.create(state)->getResult(0);
  }
  
  void visit(PrototypeAST &node) override {}

  void visit(FunctionAST &node) override {
      auto &proto = *node.getProto();
      // Function type signature
      llvm::SmallVector<mlir::Type, 4> argTypes(proto.getArgs().size(), getType({})); 
      auto funcType = builder.getFunctionType(argTypes, {}); 

      std::vector<mlir::Type> resultTypes;
      if (proto.getName() != "main") {
          resultTypes.push_back(getType({}));
      }
      funcType = builder.getFunctionType(argTypes, resultTypes);

      auto func = builder.create<FuncOp>(loc(node), proto.getName(), funcType, llvm::ArrayRef<mlir::NamedAttribute>{});
      mlir::Block *entryBlock = &func.front();
      builder.setInsertionPointToStart(entryBlock);
      
      llvm::ScopedHashTableScope<StringRef, mlir::Value> varScope(symbolTable);
      for (const auto &arg : llvm::enumerate(proto.getArgs())) {
          if (failed(declare(arg.value(), entryBlock->getArgument(arg.index())))) {
             emitError(loc(node), "error: redefinition of variable '" + arg.value() + "'");
             return;
          }
      }
      
      node.getBody()->accept(*this);
      
      if (entryBlock->empty() || !llvm::isa<ReturnOp>(entryBlock->back())) {
          mlir::OperationState state(loc(node), ReturnOp::getOperationName());
          builder.create(state);
      }
  }

  void visit(VarDeclExprAST &node) override {
      node.getInitVal()->accept(*this);
      if (!value) return;
      if (failed(declare(node.getName(), value))) {
          emitError(loc(node), "error: redefinition of variable '" + node.getName() + "'");
          value = nullptr;
      }
  }

  void visit(ReturnExprAST &node) override {
      if (node.getExpr()) {
          node.getExpr()->accept(*this);
          if (!value) return;
          mlir::OperationState state(loc(node), ReturnOp::getOperationName());
          state.addOperands(value);
          builder.create(state);
      } else {
          mlir::OperationState state(loc(node), ReturnOp::getOperationName());
          builder.create(state);
      }
  }

  void visit(BlockExprAST &node) override {
      llvm::ScopedHashTableScope<StringRef, mlir::Value> varScope(symbolTable); 
      for (auto &expr : node.getExprs()) {
          expr->accept(*this);
      }
  }

  mlir::RankedTensorType getType(llvm::ArrayRef<int64_t> shape) {
      if (shape.empty())
          return mlir::RankedTensorType::get({}, builder.getF64Type());
      return mlir::RankedTensorType::get(shape, builder.getF64Type());
  }

  mlir::UnrankedTensorType getType(std::nullopt_t) {
      return mlir::UnrankedTensorType::get(builder.getF64Type());
  }
};

} // namespace

namespace toy {

mlir::OwningOpRef<mlir::ModuleOp> mlirGen(mlir::MLIRContext &context,
                                          TranslationUnitAST &moduleAST) {
  return MLIRGenImpl(context).mlirGen(moduleAST);
}

} // namespace toy
