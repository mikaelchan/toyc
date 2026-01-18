#include "toyc/Dialect/ToyDialect.h"
#include "mlir/IR/Builders.h"
#include "mlir/IR/OpImplementation.h"
#include "mlir/Interfaces/FunctionImplementation.h"

using namespace mlir;
using namespace toy;

//===----------------------------------------------------------------------===//
// ToyDialect
//===----------------------------------------------------------------------===//

#include "ToyDialect.cpp.inc"

// Initialize the dialect
void ToyDialect::initialize() {
  addOperations<
#define GET_OP_LIST
#include "ToyOps.cpp.inc"
      >();
}

//===----------------------------------------------------------------------===//
// Toy Operations
//===----------------------------------------------------------------------===//

void FuncOp::build(mlir::OpBuilder &builder, mlir::OperationState &state,
                   llvm::StringRef name, mlir::FunctionType type,
                   llvm::ArrayRef<mlir::NamedAttribute> attrs) {
  // FunctionOpInterface provides a convenient build method, but we need to implement
  // our custom builder to match the ODS definition.
  buildWithEntryBlock(builder, state, name, type, attrs, type.getInputs());
}

// Implement parse/print for FuncOp because we set "hasCustomAssemblyFormat = 1"
// But for now, let's keep it simple or implement dummy if needed.
// Actually ODS generated header declares parse/print, so we MUST implement them.

mlir::ParseResult FuncOp::parse(mlir::OpAsmParser &parser, mlir::OperationState &result) {
    // Placeholder: minimal parsing to satisfy linker if verified.
    // In a real scenario, we implement full function parsing (signature, body).
    // For now we might encounter link error if not implemented.
    // Let's rely on standard or simply fail if called.
    
    // Dispatch to the FunctionOpInterface parser provided by MLIR?
    auto buildFuncType = [](mlir::Builder &builder, llvm::ArrayRef<mlir::Type> argTypes,
                            llvm::ArrayRef<mlir::Type> results,
                            mlir::function_interface_impl::VariadicFlag,
                            std::string &) {
      return builder.getFunctionType(argTypes, results);
    };

    return mlir::function_interface_impl::parseFunctionOp(
        parser, result, false, getFunctionTypeAttrName(result.name),
        buildFuncType, getArgAttrsAttrName(result.name),
        getResAttrsAttrName(result.name));
}

void FuncOp::print(mlir::OpAsmPrinter &p) {
    // Dispatch to FunctionOpInterface printer
    mlir::function_interface_impl::printFunctionOp(
        p, *this, false, getFunctionTypeAttrName(), getArgAttrsAttrName(),
        getResAttrsAttrName());
}



#define GET_OP_CLASSES
#include "ToyOps.cpp.inc"
