#ifndef TOY_DIALECT
#define TOY_DIALECT

include "mlir/IR/OpBase.td"

// Define the Toy dialect
def Toy_Dialect : Dialect {
  let name = "toy";
  let summary = "A high-level toy language dialect";
  let description = [{
    The Toy dialect is a minimal high-level language representation 
    for learning MLIR.
  }];
  let cppNamespace = "::toy";
}

// Base class for Toy operations
class Toy_Op<string mnemonic, list<Trait> traits = []> :
    Op<Toy_Dialect, mnemonic, traits>;

#endif // TOY_DIALECT
