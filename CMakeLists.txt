cmake_minimum_required(VERSION 3.20)
project(toyc VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find LLVM & MLIR
find_package(LLVM REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

find_package(MLIR REQUIRED CONFIG)
message(STATUS "Found MLIR ${MLIR_PACKAGE_VERSION}")
message(STATUS "Using MLIRConfig.cmake in: ${MLIR_DIR}")

list(APPEND CMAKE_MODULE_PATH "${MLIR_CMAKE_DIR}")
list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")

include(TableGen)
include(AddLLVM)
include(AddMLIR)

include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${MLIR_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

# Add include directory to the search path
include_directories(include)
include_directories(${CMAKE_BINARY_DIR}/src/mlir)

# Define executable
add_executable(toyc src/main.cpp src/Lexer.cpp src/Parser.cpp src/ASTDumper.cpp src/TokenStream.cpp)

# Link LLVM libraries
llvm_map_components_to_libnames(llvm_libs Support Core)
target_link_libraries(toyc PRIVATE ${llvm_libs})

# Warning flags & RTTI configuration
if(MSVC)
    target_compile_options(toyc PRIVATE /W4 /WX)
else()
    # LLVM is typically built with -fno-rtti. Use it to avoid linker errors.
    target_compile_options(toyc PRIVATE -fno-rtti -Wall -Wextra -Wpedantic -Wno-unused-parameter)
endif()

# Future: add dialect subdirectory
add_subdirectory(src/mlir)
target_link_libraries(toyc PRIVATE ToyDialect)
