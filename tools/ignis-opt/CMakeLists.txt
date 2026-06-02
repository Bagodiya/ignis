get_property(dialect_libs GLOBAL PROPERTY MLIR_DIALECT_LIBS)
get_property(conversion_libs GLOBAL PROPERTY MLIR_CONVERSION_LIBS)

add_llvm_executable(ignis-opt ignis-opt.cpp)
llvm_update_compile_flags(ignis-opt)
target_link_libraries(ignis-opt PRIVATE
  IgnisDialect
  IgnisTransforms
  IgnisConversion
  ${dialect_libs}
  ${conversion_libs}
  MLIRIR
  MLIROptLib
  MLIRPass
  MLIRTransforms)
mlir_check_all_link_libraries(ignis-opt)
