get_property(translation_libs GLOBAL PROPERTY MLIR_TRANSLATION_LIBS)

add_llvm_executable(ignis-translate ignis-translate.cpp)
llvm_update_compile_flags(ignis-translate)
target_link_libraries(ignis-translate PRIVATE
  ${translation_libs}
  MLIRIR
  MLIRTranslateLib
  MLIRSupport)
mlir_check_all_link_libraries(ignis-translate)
