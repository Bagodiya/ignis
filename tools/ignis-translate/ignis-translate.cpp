#include "mlir/InitAllTranslations.h"
#include "mlir/Tools/mlir-translate/MlirTranslateMain.h"

int main(int argc, char **argv) {
  // Registers the built-in translations, including the LLVM dialect ->
  // LLVM IR translation exposed as --mlir-to-llvmir.
  mlir::registerAllTranslations();
  return failed(
      mlir::mlirTranslateMain(argc, argv, "ignis translation driver\n"));
}
