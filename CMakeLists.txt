cmake_minimum_required(VERSION 3.20)
project(csafe VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find LLVM and Clang
find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")
message(STATUS "Using ClangConfig.cmake in: ${Clang_DIR}")

list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
include(AddLLVM)

# LLVM definitions and includes
add_definitions(${LLVM_DEFINITIONS})

# LLVM is typically built without RTTI — match that
if(NOT LLVM_ENABLE_RTTI)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-rtti")
endif()

# Map LLVM components to libraries (handles static vs shared builds)
# Map LLVM components needed by Clang libTooling
llvm_map_components_to_libnames(LLVM_LIBS
    core support mc option bitreader profiledata frontendopenmp
    binaryformat remarks targetparser
)

add_executable(csafe
    src/main.cpp
    src/ASTWalker.cpp
    src/CallGraph.cpp
    src/Analyzer.cpp
    src/Reporter.cpp
    src/rules/NoPointers.cpp
    src/rules/SingleDeref.cpp
    src/rules/BoundedArray.cpp
    src/rules/StackLocal.cpp
    src/rules/CalleePropagation.cpp
)

target_include_directories(csafe PRIVATE
    ${LLVM_INCLUDE_DIRS}
    ${CLANG_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src
)

# Link against Clang and LLVM libraries
target_link_libraries(csafe PRIVATE
    clangTooling
    clangFrontend
    clangSerialization
    clangDriver
    clangParse
    clangSema
    clangAnalysis
    clangAST
    clangASTMatchers
    clangBasic
    clangEdit
    clangLex
    clangRewrite
    ${LLVM_LIBS}
)

# Testing
option(CSAFE_BUILD_TESTS "Build tests" ON)
if(CSAFE_BUILD_TESTS)
    # Use local GTest from dev/ directory (installed by dev-setup.sh)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    add_subdirectory(${CMAKE_SOURCE_DIR}/dev/gtest ${CMAKE_BINARY_DIR}/gtest EXCLUDE_FROM_ALL)

    enable_testing()
    add_subdirectory(tests)
endif()
