#include "ignis/IgnisOps.h"

#include "mlir/IR/Builders.h"
#include "mlir/IR/OpImplementation.h"
#include "llvm/ADT/APFloat.h"
#include "llvm/ADT/APInt.h"

using namespace mlir;
using namespace mlir::ignis;

#include "ignis/IgnisEnums.cpp.inc"

#define GET_OP_CLASSES
#include "ignis/IgnisOps.cpp.inc"

//===----------------------------------------------------------------------===//
// ConstantOp
//===----------------------------------------------------------------------===//

LogicalResult ConstantOp::inferReturnTypes(
    MLIRContext *context, std::optional<Location> location, ValueRange operands,
    DictionaryAttr attributes, OpaqueProperties properties, RegionRange regions,
    SmallVectorImpl<Type> &inferredReturnTypes) {
  ConstantOpAdaptor adaptor(operands, attributes, properties, regions);
  inferredReturnTypes.push_back(adaptor.getValue().getType());
  return success();
}

OpFoldResult ConstantOp::fold(FoldAdaptor) { return getValue(); }

//===----------------------------------------------------------------------===//
// BinaryOp
//===----------------------------------------------------------------------===//

OpFoldResult BinaryOp::fold(FoldAdaptor adaptor) {
  auto lhs = adaptor.getLhs();
  auto rhs = adaptor.getRhs();
  if (!lhs || !rhs)
    return {};

  if (auto li = dyn_cast<IntegerAttr>(lhs)) {
    auto ri = cast<IntegerAttr>(rhs);
    APInt a = li.getValue();
    APInt b = ri.getValue();
    APInt r;
    switch (getKind()) {
    case BinaryKind::Add: r = a + b; break;
    case BinaryKind::Sub: r = a - b; break;
    case BinaryKind::Mul: r = a * b; break;
    case BinaryKind::Div:
      if (b.isZero())
        return {};
      r = a.sdiv(b);
      break;
    case BinaryKind::Mod:
      if (b.isZero())
        return {};
      r = a.srem(b);
      break;
    }
    return IntegerAttr::get(getType(), r);
  }

  if (auto lf = dyn_cast<FloatAttr>(lhs)) {
    auto rf = cast<FloatAttr>(rhs);
    APFloat a = lf.getValue();
    APFloat b = rf.getValue();
    APFloat r = a;
    auto rm = APFloat::rmNearestTiesToEven;
    switch (getKind()) {
    case BinaryKind::Add: r.add(b, rm); break;
    case BinaryKind::Sub: r.subtract(b, rm); break;
    case BinaryKind::Mul: r.multiply(b, rm); break;
    case BinaryKind::Div: r.divide(b, rm); break;
    case BinaryKind::Mod: return {};
    }
    return FloatAttr::get(getType(), r);
  }

  return {};
}

//===----------------------------------------------------------------------===//
// CmpOp
//===----------------------------------------------------------------------===//

OpFoldResult CmpOp::fold(FoldAdaptor adaptor) {
  auto lhs = adaptor.getLhs();
  auto rhs = adaptor.getRhs();
  if (!lhs || !rhs)
    return {};

  bool result = false;
  if (auto li = dyn_cast<IntegerAttr>(lhs)) {
    APInt a = li.getValue();
    APInt b = cast<IntegerAttr>(rhs).getValue();
    switch (getPredicate()) {
    case CmpKind::Lt: result = a.slt(b); break;
    case CmpKind::Le: result = a.sle(b); break;
    case CmpKind::Gt: result = a.sgt(b); break;
    case CmpKind::Ge: result = a.sge(b); break;
    case CmpKind::Eq: result = a == b; break;
    case CmpKind::Ne: result = a != b; break;
    }
  } else if (auto lf = dyn_cast<FloatAttr>(lhs)) {
    APFloat a = lf.getValue();
    APFloat b = cast<FloatAttr>(rhs).getValue();
    APFloat::cmpResult c = a.compare(b);
    switch (getPredicate()) {
    case CmpKind::Lt: result = c == APFloat::cmpLessThan; break;
    case CmpKind::Le:
      result = c == APFloat::cmpLessThan || c == APFloat::cmpEqual;
      break;
    case CmpKind::Gt: result = c == APFloat::cmpGreaterThan; break;
    case CmpKind::Ge:
      result = c == APFloat::cmpGreaterThan || c == APFloat::cmpEqual;
      break;
    case CmpKind::Eq: result = c == APFloat::cmpEqual; break;
    case CmpKind::Ne: result = c != APFloat::cmpEqual; break;
    }
  } else {
    return {};
  }
  return BoolAttr::get(getContext(), result);
}

//===----------------------------------------------------------------------===//
// NegOp / NotOp
//===----------------------------------------------------------------------===//

OpFoldResult NegOp::fold(FoldAdaptor adaptor) {
  auto v = adaptor.getOperand();
  if (auto i = dyn_cast_or_null<IntegerAttr>(v))
    return IntegerAttr::get(getType(), -i.getValue());
  if (auto f = dyn_cast_or_null<FloatAttr>(v))
    return FloatAttr::get(getType(), -f.getValue());
  return {};
}

OpFoldResult NotOp::fold(FoldAdaptor adaptor) {
  if (auto b = dyn_cast_or_null<IntegerAttr>(adaptor.getOperand()))
    return BoolAttr::get(getContext(), b.getValue().isZero());
  return {};
}

//===----------------------------------------------------------------------===//
// CallOp (CallOpInterface)
//===----------------------------------------------------------------------===//

CallInterfaceCallable CallOp::getCallableForCallee() {
  return getCalleeAttr();
}

void CallOp::setCalleeFromCallable(CallInterfaceCallable callee) {
  setCalleeAttr(cast<SymbolRefAttr>(callee));
}

Operation::operand_range CallOp::getArgOperands() { return getArgs(); }

MutableOperandRange CallOp::getArgOperandsMutable() {
  return getArgsMutable();
}

//===----------------------------------------------------------------------===//
// IfOp
//===----------------------------------------------------------------------===//

LogicalResult IfOp::verify() {
  if (getThenRegion().empty())
    return emitOpError("'then' region must not be empty");
  if (!isa<YieldOp>(getThenRegion().front().getTerminator()))
    return emitOpError("'then' region must end with ignis.yield");
  if (!getElseRegion().empty()) {
    if (!isa<YieldOp>(getElseRegion().front().getTerminator()))
      return emitOpError("'else' region must end with ignis.yield");
  }
  return success();
}
