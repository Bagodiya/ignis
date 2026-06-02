#ifndef IGNIS_DIALECT_TD
#define IGNIS_DIALECT_TD

include "mlir/IR/OpBase.td"

def Ignis_Dialect : Dialect {
  let name = "ignis";
  let summary = "A minimal statically-typed language dialect.";
  let description = [{
    The `ignis` dialect models the high-level operations of the ignis language
    close to its source semantics: constants, binary/comparison/unary
    arithmetic, structured control flow, calls, returns and a print builtin.
    It is lowered to the standard `arith`, `scf`, `func` and `memref` dialects.
  }];
  let cppNamespace = "::mlir::ignis";
  let useDefaultTypePrinterParser = 0;
  let hasConstantMaterializer = 1;
}

class Ignis_Op<string mnemonic, list<Trait> traits = []>
    : Op<Ignis_Dialect, mnemonic, traits>;

def IgnisScalar : AnyTypeOf<[I64, F64, I1]>;

#endif // IGNIS_DIALECT_TD
