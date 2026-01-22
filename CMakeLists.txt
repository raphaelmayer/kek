cmake_minimum_required(VERSION 3.10)

# Set the project name
project(kek)

# Specify the C++ standard
# set(CMAKE_CXX_STANDARD 18)
# set(CMAKE_CXX_STANDARD_REQUIRED True)

# Find LLVM package
find_package(LLVM REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

# Include LLVM directories
include_directories(${LLVM_INCLUDE_DIRS})
separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
add_definitions(${LLVM_DEFINITIONS_LIST})

# Add the source files
set(SOURCES
    src/kek.cpp
    src/ast/BinaryExprNode.cpp
    src/ast/CallExprNode.cpp
    # src/ast/ExprNode.cpp
    src/ast/ForExprNode.cpp
    src/ast/FunctionNode.cpp
    src/ast/IfExprNode.cpp
    src/ast/NumberExprNode.cpp
    src/ast/PrototypeNode.cpp
    src/ast/UnaryExprNode.cpp
    src/ast/VarExprNode.cpp
    src/ast/VariableExprNode.cpp
)

# Create the executable
add_executable(kek ${SOURCES})

# Link against LLVM libraries
llvm_map_components_to_libnames(llvm_libs support core irreader)
target_link_libraries(kek ${llvm_libs})

# Set additional compilation flags
set_target_properties(kek PROPERTIES
    COMPILE_FLAGS "-g -O3"
)

# Optionally, you can add the LLVM flags directly to the target
# This ensures that the same flags used in manual compilation are applied
target_compile_options(kek PRIVATE ${LLVM_CXX_FLAGS})
target_link_options(kek PRIVATE ${LLVM_LINK_FLAGS})

# clang++-18 -g -O3 src/kek.cpp src/ast/NumberExprNode.cpp src/ast/BinaryExprNode.cpp src/ast/CallExprNode.cpp src/ast/ForExprNode.cpp src/ast/FunctionNode.cpp src/ast/IfExprNode.cpp src/ast/PrototypeNode.cpp src/ast/UnaryExprNode.cpp src/ast/VarExprNode.cpp src/ast/VariableExprNode.cpp `llvm-config-18 --cxxflags --ldflags --system-libs --libs all` -o kek
