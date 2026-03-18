#include "Analyzer.h"
#include "rules/NoPointers.h"
#include "rules/SingleDeref.h"
#include "rules/BoundedArray.h"
#include "rules/StackLocal.h"
#include "rules/CalleePropagation.h"

namespace csafe {

Analyzer::Analyzer(std::map<std::string, FunctionInfo> &functions)
    : functions(functions), callgraph(functions) {
    registerRules();
}

void Analyzer::registerRules() {
    rules.push_back(std::make_unique<NoPointersRule>());
    rules.push_back(std::make_unique<SingleDerefRule>());
    rules.push_back(std::make_unique<BoundedArrayRule>());
    rules.push_back(std::make_unique<StackLocalRule>());
    rules.push_back(std::make_unique<CalleePropagationRule>());
}

void Analyzer::analyze() {
    // Build callgraph and get analysis order
    callgraph.build();
    auto order = callgraph.topologicalSort();

    // Mark recursive functions as UNPROVEN before analysis
    for (const auto &name : callgraph.getCyclicFunctions()) {
        if (functions.count(name)) {
            auto &func = functions[name];
            func.classification = FunctionInfo::UNPROVEN;
            func.failureReasons.push_back(
                "Function is part of a recursive cycle");
        }
    }

    // Bottom-up analysis in topological order
    for (const auto &name : order) {
        if (!functions.count(name))
            continue;
        auto &func = functions[name];

        // Skip already-classified functions (e.g., recursive ones)
        if (func.classification != FunctionInfo::UNANALYZED)
            continue;

        classifyFunction(func);
    }

    // Anything still unanalyzed is UNPROVEN
    for (auto &[name, func] : functions) {
        if (func.classification == FunctionInfo::UNANALYZED) {
            func.classification = FunctionInfo::UNPROVEN;
            func.failureReasons.push_back("No rule could prove this function safe");
        }
    }
}

void Analyzer::classifyFunction(FunctionInfo &func) {
    // Check for automatic UNPROVEN conditions
    if (func.hasVarArgs) {
        func.classification = FunctionInfo::UNPROVEN;
        func.failureReasons.push_back("Function uses variadic arguments");
        return;
    }
    if (func.hasFunctionPointers) {
        func.classification = FunctionInfo::UNPROVEN;
        func.failureReasons.push_back("Function uses function pointers");
        return;
    }
    if (func.hasVoidPointers) {
        func.classification = FunctionInfo::UNPROVEN;
        func.failureReasons.push_back("Function uses void pointers");
        return;
    }
    if (func.hasSetjmp) {
        func.classification = FunctionInfo::UNPROVEN;
        func.failureReasons.push_back("Function uses setjmp/longjmp");
        return;
    }
    if (func.hasSignalHandler) {
        func.classification = FunctionInfo::UNPROVEN;
        func.failureReasons.push_back("Function installs signal handlers");
        return;
    }

    // Try each rule — if any proves the function safe, we're done
    for (const auto &rule : rules) {
        auto result = rule->check(func, functions);
        if (result.proven) {
            func.classification = FunctionInfo::SAFE;
            func.appliedRules.push_back(rule->name());
            return;
        }
    }

    // No rule could prove safety
    func.classification = FunctionInfo::UNPROVEN;

    // Collect reasons from all rules for the report
    for (const auto &rule : rules) {
        auto result = rule->check(func, functions);
        if (!result.proven && !result.reason.empty()) {
            func.failureReasons.push_back(
                "[" + rule->name() + "] " + result.reason);
        }
    }
}

} // namespace csafe
