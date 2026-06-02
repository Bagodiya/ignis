#ifndef IGNIS_OPS_TD
#define IGNIS_OPS_TD

include "ignis/IgnisDialect.td"
include "mlir/Interfaces/SideEffectInterfaces.td"
include "mlir/Interfaces/InferTypeOpInterface.td"
include "mlir/Interfaces/ControlFlowInterfaces.td"
include "mlir/IR/EnumAttr.td"

//===----------------------------------------------------------------------===//
// Enums
//===----------------------------------------------------------------------===//

def BIN_Add : I64EnumAttrCase<"Add", 0, "add">;
def BIN_Sub : I64EnumAttrCase<"Sub", 1, "sub">;
def BIN_Mul : I64EnumAttrCase<"Mul", 2, "mul">;
def BIN_Div : I64EnumAttrCase<"Div", 3, "div">;
def BIN_Mod : I64EnumAttrCase<"Mod", 4, "mod">;

def Ignis_BinaryKind : I64EnumAttr<"BinaryKind",
    "ignis binary arithmetic kind",
    [BIN_Add, BIN_Sub, BIN_Mul, BIN_Div, BIN_Mod]> {
  let cppNamespace = "::mlir::ignis";
}

def CMP_Lt : I64EnumAttrCase<"Lt", 0, "lt">;
def CMP_Le : I64EnumAttrCase<"Le", 1, "le">;
def CMP_Gt : I64EnumAttrCase<"Gt", 2, "gt">;
def CMP_Ge : I64EnumAttrCase<"Ge", 3, "ge">;
def CMP_Eq : I64EnumAttrCase<"Eq", 4, "eq">;
def CMP_Ne : I64EnumAttrCase<"Ne", 5, "ne">;

def Ignis_CmpKind : I64EnumAttr<"CmpKind",
    "ignis comparison predicate",
    [CMP_Lt, CMP_Le, CMP_Gt, CMP_Ge, CMP_Eq, CMP_Ne]> {
  let cppNamespace = "::mlir::ignis";
}

//===----------------------------------------------------------------------===//
// Constant
//===----------------------------------------------------------------------===//

def Ignis_ConstantOp : Ignis_Op<"const",
    [Pure, ConstantLike,
     DeclareOpInterfaceMethods<InferTypeOpInterface>]> {
  let summary = "A typed scalar constant.";
  let arguments = (ins TypedAttrInterface:$value);
  let results = (outs IgnisScalar:$result);
  let assemblyFormat = "$value attr-dict";
  let hasFolder = 1;
}

//===----------------------------------------------------------------------===//
// Arithmetic
//===----------------------------------------------------------------------===//

def Ignis_BinaryOp : Ignis_Op<"binary",
    [Pure, SameOperandsAndResultType]> {
  let summary = "Binary arithmetic on matching scalar operands.";
  let arguments = (ins Ignis_BinaryKind:$kind,
                       IgnisScalar:$lhs, IgnisScalar:$rhs);
  let results = (outs IgnisScalar:$result);
  let assemblyFormat = "$kind $lhs `,` $rhs attr-dict `:` type($result)";
  let hasFolder = 1;
}

def Ignis_CmpOp : Ignis_Op<"cmp", [Pure, SameTypeOperands]> {
  let summary = "Comparison producing an i1.";
  let arguments = (ins Ignis_CmpKind:$predicate,
                       IgnisScalar:$lhs, IgnisScalar:$rhs);
  let results = (outs I1:$result);
  let assemblyFormat =
      "$predicate $lhs `,` $rhs attr-dict `:` type($lhs)";
  let hasFolder = 1;
}

def Ignis_NegOp : Ignis_Op<"neg", [Pure, SameOperandsAndResultType]> {
  let summary = "Arithmetic negation.";
  let arguments = (ins IgnisScalar:$operand);
  let results = (outs IgnisScalar:$result);
  let assemblyFormat = "$operand attr-dict `:` type($result)";
  let hasFolder = 1;
}

def Ignis_NotOp : Ignis_Op<"not", [Pure]> {
  let summary = "Logical not on a bool.";
  let arguments = (ins I1:$operand);
  let results = (outs I1:$result);
  let assemblyFormat = "$operand attr-dict";
  let hasFolder = 1;
}

//===----------------------------------------------------------------------===//
// Builtins / calls / returns
//===----------------------------------------------------------------------===//

def Ignis_PrintOp : Ignis_Op<"print"> {
  let summary = "Prints a scalar value followed by a newline.";
  let arguments = (ins IgnisScalar:$value);
  let assemblyFormat = "$value attr-dict `:` type($value)";
}

def Ignis_CallOp : Ignis_Op<"call",
    [DeclareOpInterfaceMethods<CallOpInterface>]> {
  let summary = "Call to a function defined with func.func.";
  let arguments = (ins FlatSymbolRefAttr:$callee, Variadic<IgnisScalar>:$args);
  let results = (outs Optional<IgnisScalar>:$result);
  let assemblyFormat =
      "$callee `(` $args `)` attr-dict `:` functional-type($args, results)";
}

def Ignis_ReturnOp : Ignis_Op<"return",
    [Terminator, ReturnLike]> {
  let summary = "Function return terminator.";
  let arguments = (ins Variadic<IgnisScalar>:$operands);
  let assemblyFormat = "($operands^ `:` type($operands))? attr-dict";
}

//===----------------------------------------------------------------------===//
// Structured control flow
//===----------------------------------------------------------------------===//

def Ignis_YieldOp : Ignis_Op<"yield",
    [Terminator, ReturnLike,
     ParentOneOf<["IfOp", "WhileOp"]>]> {
  let summary = "Terminator for ignis.if / ignis.while body regions.";
  let arguments = (ins);
  let assemblyFormat = "attr-dict";
}

def Ignis_ConditionOp : Ignis_Op<"condition",
    [Terminator, ParentOneOf<["WhileOp"]>]> {
  let summary = "Terminator of an ignis.while condition region.";
  let arguments = (ins I1:$condition);
  let assemblyFormat = "$condition attr-dict";
}

def Ignis_IfOp : Ignis_Op<"if",
    [RecursiveMemoryEffects, NoRegionArguments]> {
  let summary = "Structured conditional with an optional else region.";
  let arguments = (ins I1:$condition);
  let regions = (region SizedRegion<1>:$thenRegion, AnyRegion:$elseRegion);
  let assemblyFormat = [{
    $condition $thenRegion (`else` $elseRegion^)? attr-dict
  }];
  let hasVerifier = 1;
}

def Ignis_WhileOp : Ignis_Op<"while",
    [RecursiveMemoryEffects, NoRegionArguments]> {
  let summary = "Structured loop: a condition region and a body region.";
  let arguments = (ins);
  let regions = (region SizedRegion<1>:$condRegion, SizedRegion<1>:$bodyRegion);
  let assemblyFormat = [{
    $condRegion `do` $bodyRegion attr-dict
  }];
}

#endif // IGNIS_OPS_TD
