set(LLVM_TARGET_DEFINITIONS ../../include/toyc/Dialect/ToyDialect.td)
mlir_tablegen(ToyDialect.h.inc -gen-dialect-decls)
mlir_tablegen(ToyDialect.cpp.inc -gen-dialect-defs)
add_public_tablegen_target(ToyDialectIncGen)

set(LLVM_TARGET_DEFINITIONS ../../include/toyc/Dialect/ToyOps.td)
mlir_tablegen(ToyOps.h.inc -gen-op-decls)
mlir_tablegen(ToyOps.cpp.inc -gen-op-defs)
add_public_tablegen_target(ToyOpsIncGen)

add_mlir_dialect_library(ToyDialect
  ToyDialect.cpp
  MLIRGen.cpp

  ADDITIONAL_HEADER_DIRS
  ${PROJECT_SOURCE_DIR}/include/toyc/Dialect

  DEPENDS
  ToyDialectIncGen
  ToyOpsIncGen

  LINK_LIBS PUBLIC
  MLIRIR
  MLIRSideEffectInterfaces
  MLIRCallInterfaces
  MLIRCastInterfaces
  MLIRFunctionInterfaces
  MLIRBytecodeOpInterface
)


