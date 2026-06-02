add_library(IgnisFrontend STATIC
  Lexer.cpp
  Parser.cpp
  Sema.cpp
  Interpreter.cpp)
target_include_directories(IgnisFrontend PUBLIC ${PROJECT_SOURCE_DIR}/include)
