#ifndef IGNIS_IGNISOPS_H
#define IGNIS_IGNISOPS_H

#include "ignis/IgnisDialect.h"

#include "mlir/Bytecode/BytecodeOpInterface.h"
#include "mlir/IR/Builders.h"
#include "mlir/IR/BuiltinTypes.h"
#include "mlir/IR/OpDefinition.h"
#include "mlir/IR/OpImplementation.h"
#include "mlir/Interfaces/CallInterfaces.h"
#include "mlir/Interfaces/ControlFlowInterfaces.h"
#include "mlir/Interfaces/InferTypeOpInterface.h"
#include "mlir/Interfaces/SideEffectInterfaces.h"

#include "ignis/IgnisEnums.h.inc"

#define GET_OP_CLASSES
#include "ignis/IgnisOps.h.inc"

#endif // IGNIS_IGNISOPS_H
