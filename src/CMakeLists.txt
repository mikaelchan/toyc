set(LLVM_LINK_COMPONENTS
  Core
  Support
  AsmParser
)

add_llvm_executable(toyc
  main.cpp
  Parser.cpp
  Lexer.cpp
)

llvm_map_components_to_libnames(llvm_libs ${LLVM_LINK_COMPONENTS})

target_link_libraries(toyc
  PRIVATE
  ${llvm_libs}
  MLIRIR
  MLIRSupport
  MLIRParser
)
