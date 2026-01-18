#include "toyc/ASTDumper.h"
#include "llvm/Support/raw_ostream.h"

namespace toy {

void ASTDumper::visit(LiteralExprAST &node) {
    indent();
    llvm::outs() << "Literal: <";
    for (auto d : node.getDims()) llvm::outs() << d << " ";
    llvm::outs() << "> [";
    for (size_t i = 0; i < node.getValues().size(); ++i) {
        llvm::outs() << node.getValues()[i] << (i == node.getValues().size() - 1 ? "" : ", ");
    }
    llvm::outs() << "]\n";
}

void ASTDumper::visit(VariableExprAST &node) {
    indent();
    llvm::outs() << "Variable: " << node.getName() << "\n";
}

void ASTDumper::visit(BinaryExprAST &node) {
    indent();
    llvm::outs() << "Binary: " << node.getOp() << "\n";
    indentLevel_++;
    if (node.getLHS()) node.getLHS()->accept(*this);
    if (node.getRHS()) node.getRHS()->accept(*this);
    indentLevel_--;
}

void ASTDumper::visit(CallExprAST &node) {
    indent();
    llvm::outs() << "Call: " << node.getCallee() << "\n";
    indentLevel_++;
    for (const auto &arg : node.getArgs()) {
        arg->accept(*this);
    }
    indentLevel_--;
}

void ASTDumper::visit(VarDeclExprAST &node) {
    indent();
    llvm::outs() << "VarDecl: " << node.getName();
    if (node.getInitVal()) {
        llvm::outs() << " =\n";
        indentLevel_++;
        node.getInitVal()->accept(*this);
        indentLevel_--;
    } else {
        llvm::outs() << "\n";
    }
}

void ASTDumper::visit(ReturnExprAST &node) {
    indent();
    llvm::outs() << "Return\n";
    if (node.getExpr()) {
        indentLevel_++;
        node.getExpr()->accept(*this);
        indentLevel_--;
    }
}

void ASTDumper::visit(BlockExprAST &node) {
    indent();
    llvm::outs() << "Block {\n";
    indentLevel_++;
    for (const auto &expr : node.getExprs()) {
        expr->accept(*this);
    }
    indentLevel_--;
    indent();
    llvm::outs() << "}\n";
}

void ASTDumper::visit(PrototypeAST &node) {
    indent();
    llvm::outs() << "Prototype: " << node.getName() << "(";
    const auto &args = node.getArgs();
    for (size_t i = 0; i < args.size(); ++i) {
        llvm::outs() << args[i] << (i == args.size() - 1 ? "" : ", ");
    }
    llvm::outs() << ")\n";
}

void ASTDumper::visit(FunctionAST &node) {
    if (node.getProto()) node.getProto()->accept(*this);
    if (node.getBody()) {
        node.getBody()->accept(*this);
    }
}

} // namespace toy
