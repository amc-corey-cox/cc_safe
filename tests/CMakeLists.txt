add_executable(csafe_tests
    test_rules.cpp
    ../src/ASTWalker.cpp
    ../src/CallGraph.cpp
    ../src/Analyzer.cpp
    ../src/Reporter.cpp
    ../src/rules/NoPointers.cpp
    ../src/rules/SingleDeref.cpp
    ../src/rules/BoundedArray.cpp
    ../src/rules/StackLocal.cpp
    ../src/rules/CalleePropagation.cpp
)

target_include_directories(csafe_tests PRIVATE
    ${LLVM_INCLUDE_DIRS}
    ${CLANG_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(csafe_tests PRIVATE
    gtest_main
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

# Point tests at fixture source directory and copy to build dir
target_compile_definitions(csafe_tests PRIVATE
    TEST_FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures"
)
file(COPY ${CMAKE_SOURCE_DIR}/tests/fixtures DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

# Use add_test instead of gtest_discover_tests to avoid Python dependency
add_test(NAME csafe_tests COMMAND csafe_tests)
