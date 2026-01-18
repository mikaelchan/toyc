#pragma once

#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/OwningOpRef.h"
#include <memory>

namespace mlir {
class MLIRContext;
} // namespace mlir

namespace toy {
class TranslationUnitAST;

/// Emit IR for the given AST, returns a newly created MLIR module or nullptr on
/// failure.
mlir::OwningOpRef<mlir::ModuleOp> mlirGen(mlir::MLIRContext &context,
                                          TranslationUnitAST &moduleAST);

} // namespace toy
