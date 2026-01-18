#ifndef TOY_OPS
#define TOY_OPS

include "mlir/IR/OpBase.td"
include "toyc/Dialect/ToyDialect.td"
include "mlir/Interfaces/SideEffectInterfaces.td"
include "mlir/Interfaces/FunctionInterfaces.td"
include "mlir/Interfaces/CallInterfaces.td"

//===----------------------------------------------------------------------===//
// Toy Operations
//===----------------------------------------------------------------------===//

def AddOp : Toy_Op<"add", [Pure, AllTypesMatch<["lhs", "rhs", "result"]>]> {
  let summary = "element-wise addition operation";
  let arguments = (ins F64Tensor:$lhs, F64Tensor:$rhs);
  let results = (outs F64Tensor:$result);
  
}

def MulOp : Toy_Op<"mul", [Pure, AllTypesMatch<["lhs", "rhs", "result"]>]> {
  let summary = "element-wise multiplication operation";
  let arguments = (ins F64Tensor:$lhs, F64Tensor:$rhs);
  let results = (outs F64Tensor:$result);
  
  let assemblyFormat = "$lhs `,` $rhs attr-dict `:` type($result)";
}

def GenericCallOp : Toy_Op<"generic_call"> {
  let summary = "generic call operation";
  let description = [{
    Generic calls represent calls to a user defined function that needs to
    be specialized for the shape of its arguments. The callee name is attached
    as a symbol reference via an attribute. The arguments list must match the
    arguments expected by the callee.
  }];
  
  let arguments = (ins FlatSymbolRefAttr:$callee, Variadic<F64Tensor>:$inputs);
  let results = (outs F64Tensor:$result);
  
  let assemblyFormat = "$callee `(` $inputs `)` attr-dict `:` functional-type($inputs, $result)";
}

//===----------------------------------------------------------------------===//
// Toy Operations
//===----------------------------------------------------------------------===//

def ConstantOp : Toy_Op<"constant", [Pure]> {
  let summary = "constant";
  let description = [{
    Constant operation turns a literal into an SSA value. The data is attached
    to the operation as an attribute.
  }];
  
  let arguments = (ins F64ElementsAttr:$value);
  let results = (outs F64Tensor:$res);
  
  // Custom builders can be added here
}

def PrintOp : Toy_Op<"print"> {
  let summary = "print operation";
  let description = [{
    The "print" builtin function prints a given input tensor, and produces
    no results.
  }];
  
  let arguments = (ins AnyTypeOf<[F64Tensor, F64MemRef]>:$input);
}

def TransposeOp : Toy_Op<"transpose", [Pure]> {
  let summary = "transpose operation";
  
  let arguments = (ins F64Tensor:$input);
  let results = (outs F64Tensor:$res);
  
  let assemblyFormat = "$input attr-dict `:` type($input) `to` type($res)";
}

def ReshapeOp : Toy_Op<"reshape", [Pure]> {
  let summary = "reshape operation";
  
  let arguments = (ins F64Tensor:$input);
  let results = (outs F64Tensor:$res);
  
  let assemblyFormat = "$input attr-dict `:` type($input) `to` type($res)";
}

def FuncOp : Toy_Op<"func", [
    FunctionOpInterface, IsolatedFromAbove
  ]> {
  let summary = "user defined function operation";
  let description = [{
    The "toy.func" operation represents a user defined function. These are
    callable SSA-region operations that contain Toy computations.
  }];

  let arguments = (ins
    SymbolNameAttr:$sym_name,
    TypeAttrOf<FunctionType>:$function_type,
    OptionalAttr<DictArrayAttr>:$arg_attrs,
    OptionalAttr<DictArrayAttr>:$res_attrs
  );
  let regions = (region AnyRegion:$body);

  let builders = [OpBuilder<(ins
    "llvm::StringRef":$name, "mlir::FunctionType":$type,
    CArg<"llvm::ArrayRef<mlir::NamedAttribute>", "{}">:$attrs)
  >];
  
  let extraClassDeclaration = [{
    // FunctionOpInterface Helper methods
    llvm::StringRef getArgumentName(unsigned idx) { return ""; } 
    llvm::ArrayRef<mlir::Type> getArgumentTypes() { return getFunctionType().getInputs(); }
    llvm::ArrayRef<mlir::Type> getResultTypes() { return getFunctionType().getResults(); }
    ::mlir::Region *getCallableRegion() { return &getBody(); }
  }];
  
  let hasCustomAssemblyFormat = 1;
}

def ReturnOp : Toy_Op<"return", [Pure, HasParent<"FuncOp">, Terminator]> {
  let summary = "return operation";
  let description = [{
    The "return" operation represents a return operation within a function.
    The operation takes an optional operand and produces no results.
  }];

  let arguments = (ins Variadic<F64Tensor>:$input);
  
  let assemblyFormat = "($input^)? attr-dict `:` type($input)";
}

#endif // TOY_OPS
