#ifndef IGNIS_IRGEN_H
#define IGNIS_IRGEN_H

#include "ignis/AST.h"

#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/OwningOpRef.h"

namespace ignis {

// Lowers a type-checked program to an MLIR module in the ignis dialect.
// Returns a null module on failure.
mlir::OwningOpRef<mlir::ModuleOp> emitModule(mlir::MLIRContext &context,
                                             Program &program,
                                             const std::string &filename);

} // namespace ignis

#endif // IGNIS_IRGEN_H
