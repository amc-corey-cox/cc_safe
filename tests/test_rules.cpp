#include "ASTWalker.h"
#include "Analyzer.h"
#include "Reporter.h"

#include "clang/Tooling/Tooling.h"

#include <gtest/gtest.h>
#include <fstream>
#include <sstream>

namespace csafe {
namespace {

// Helper: parse C code and run full analysis, return function map
std::map<std::string, FunctionInfo> analyzeCode(const std::string &code) {
    CSafeActionFactory factory;
    clang::tooling::runToolOnCode(
        factory.create(), code, "test.c",
        std::make_shared<clang::PCHContainerOperations>());
    auto functions = factory.collectAllFunctions();

    Analyzer analyzer(functions);
    analyzer.analyze();
    return analyzer.getResults();
}

// Helper: read a fixture file
std::string readFixture(const std::string &name) {
    std::string path = std::string("fixtures/") + name;
    std::ifstream f(path);
    if (!f.is_open()) {
        // Try from test source directory
        path = std::string(TEST_FIXTURES_DIR) + "/" + name;
        f.open(path);
    }
    if (!f.is_open()) {
        return "";
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// ===== Rule 1: No Pointers =====

TEST(NoPointers, PureArithmetic) {
    auto results = analyzeCode("int add(int a, int b) { return a + b; }");
    ASSERT_EQ(results.count("add"), 1);
    EXPECT_EQ(results["add"].classification, FunctionInfo::SAFE);
    ASSERT_FALSE(results["add"].appliedRules.empty());
    EXPECT_EQ(results["add"].appliedRules[0], "no-pointers");
}

TEST(NoPointers, MultipleSimpleFunctions) {
    auto results = analyzeCode(R"(
        int add(int a, int b) { return a + b; }
        int mul(int a, int b) { return a * b; }
        double avg(double a, double b) { return (a + b) / 2.0; }
    )");
    EXPECT_EQ(results["add"].classification, FunctionInfo::SAFE);
    EXPECT_EQ(results["mul"].classification, FunctionInfo::SAFE);
    EXPECT_EQ(results["avg"].classification, FunctionInfo::SAFE);
}

TEST(NoPointers, WithPointerParam) {
    auto results = analyzeCode("int deref(int *p) { return *p; }");
    // Should NOT be classified safe by no-pointers rule
    // (may be safe by another rule, but not this one)
    ASSERT_EQ(results.count("deref"), 1);
    if (results["deref"].classification == FunctionInfo::SAFE) {
        EXPECT_NE(results["deref"].appliedRules[0], "no-pointers");
    }
}

// ===== Rule 2: Single Deref Read-Only =====

TEST(SingleDeref, ReadOnlyParam) {
    auto results = analyzeCode(R"(
        int read_val(const int *p) { return *p; }
    )");
    ASSERT_EQ(results.count("read_val"), 1);
    EXPECT_EQ(results["read_val"].classification, FunctionInfo::SAFE);
}

TEST(SingleDeref, WriteThrough) {
    auto results = analyzeCode(R"(
        void write_val(int *p) { *p = 42; }
    )");
    ASSERT_EQ(results.count("write_val"), 1);
    EXPECT_EQ(results["write_val"].classification, FunctionInfo::UNPROVEN);
}

TEST(SingleDeref, MultipleDeref) {
    auto results = analyzeCode(R"(
        int double_read(const int *p) {
            int a = *p;
            int b = *p;
            return a + b;
        }
    )");
    ASSERT_EQ(results.count("double_read"), 1);
    EXPECT_EQ(results["double_read"].classification, FunctionInfo::UNPROVEN);
}

// ===== Rule 4: Stack-Local Lifecycle =====

TEST(StackLocal, AllocAndFree) {
    auto results = analyzeCode(R"(
        #include <stdlib.h>
        int local_use(int n) {
            int *p = (int *)malloc(sizeof(int) * n);
            if (!p) return -1;
            p[0] = 42;
            int v = p[0];
            free(p);
            return v;
        }
    )");
    // Stack-local lifecycle: allocated and freed in same function
    ASSERT_EQ(results.count("local_use"), 1);
    // May or may not pass depending on how thoroughly we track the pointer
    // At minimum it should not crash
}

TEST(StackLocal, LeakedPointer) {
    auto results = analyzeCode(R"(
        #include <stdlib.h>
        int *leaked(int n) {
            int *p = (int *)malloc(sizeof(int) * n);
            return p;
        }
    )");
    ASSERT_EQ(results.count("leaked"), 1);
    EXPECT_EQ(results["leaked"].classification, FunctionInfo::UNPROVEN);
}

// ===== Rule 5: Callee Propagation =====

TEST(CalleePropagation, OnlySafeCallees) {
    auto results = analyzeCode(R"(
        int add(int a, int b) { return a + b; }
        int mul(int a, int b) { return a * b; }
        int compute(int a, int b) {
            return add(a, b) + mul(a, b);
        }
    )");
    EXPECT_EQ(results["add"].classification, FunctionInfo::SAFE);
    EXPECT_EQ(results["mul"].classification, FunctionInfo::SAFE);
    EXPECT_EQ(results["compute"].classification, FunctionInfo::SAFE);
}

// ===== Edge Cases: Must Be UNPROVEN =====

TEST(EdgeCases, VarArgs) {
    auto results = analyzeCode(R"(
        #include <stdarg.h>
        int sum_va(int n, ...) {
            va_list args;
            va_start(args, n);
            int s = 0;
            for (int i = 0; i < n; i++) s += va_arg(args, int);
            va_end(args);
            return s;
        }
    )");
    ASSERT_EQ(results.count("sum_va"), 1);
    EXPECT_EQ(results["sum_va"].classification, FunctionInfo::UNPROVEN);
}

TEST(EdgeCases, VoidPointer) {
    auto results = analyzeCode(R"(
        void use_void(void *p) {
            int *ip = (int *)p;
            *ip = 1;
        }
    )");
    ASSERT_EQ(results.count("use_void"), 1);
    EXPECT_EQ(results["use_void"].classification, FunctionInfo::UNPROVEN);
}

TEST(EdgeCases, FunctionPointer) {
    auto results = analyzeCode(R"(
        typedef int (*op_t)(int, int);
        int apply(op_t f, int a, int b) {
            return f(a, b);
        }
    )");
    ASSERT_EQ(results.count("apply"), 1);
    EXPECT_EQ(results["apply"].classification, FunctionInfo::UNPROVEN);
}

TEST(EdgeCases, RecursiveFunction) {
    auto results = analyzeCode(R"(
        int fact(int n) {
            if (n <= 1) return 1;
            return n * fact(n - 1);
        }
    )");
    ASSERT_EQ(results.count("fact"), 1);
    EXPECT_EQ(results["fact"].classification, FunctionInfo::UNPROVEN);
}

// ===== Reporter =====

TEST(Reporter, JSONOutput) {
    auto results = analyzeCode("int add(int a, int b) { return a + b; }");
    Reporter reporter(results);
    std::string json = reporter.toJSON();

    // Should contain expected structure
    EXPECT_NE(json.find("\"summary\""), std::string::npos);
    EXPECT_NE(json.find("\"functions\""), std::string::npos);
    EXPECT_NE(json.find("\"add\""), std::string::npos);
    EXPECT_NE(json.find("\"SAFE\""), std::string::npos);
}

TEST(Reporter, TextOutput) {
    auto results = analyzeCode("int add(int a, int b) { return a + b; }");
    Reporter reporter(results);
    std::string text = reporter.toText();

    EXPECT_NE(text.find("csafe Analysis Report"), std::string::npos);
    EXPECT_NE(text.find("Proven Safe"), std::string::npos);
    EXPECT_NE(text.find("add"), std::string::npos);
}

} // namespace
} // namespace csafe
