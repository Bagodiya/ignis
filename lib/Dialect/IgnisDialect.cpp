#include "ignis/IgnisDialect.h"
#include "ignis/IgnisOps.h"

#include "mlir/IR/Builders.h"
#include "mlir/IR/DialectImplementation.h"

using namespace mlir;
using namespace mlir::ignis;

#include "ignis/IgnisOpsDialect.cpp.inc"

void IgnisDialect::initialize() {
  addOperations<
#define GET_OP_LIST
#include "ignis/IgnisOps.cpp.inc"
      >();
}

Operation *IgnisDialect::materializeConstant(OpBuilder &builder, Attribute value,
                                             Type type, Location loc) {
  auto typed = dyn_cast<TypedAttr>(value);
  if (!typed || typed.getType() != type)
    return nullptr;
  return builder.create<ConstantOp>(loc, type, typed);
}
