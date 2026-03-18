#include "CalleePropagation.h"

namespace csafe {

RuleResult CalleePropagationRule::check(
    const FunctionInfo &func,
    const std::map<std::string, FunctionInfo> &allFunctions) const {

    // This rule requires that the function has pointers but passes them
    // only to proven-safe callees
    if (!func.hasAnyPointers()) {
        return {false, "No pointers (use no-pointers rule instead)"};
    }

    if (func.hasPointerReturn) {
        return {false, "Function returns a pointer"};
    }

    // All pointers must not be stored, returned, or have unsafe operations
    for (const auto &param : func.pointerParams) {
        if (param.isStored || param.isReturned) {
            return {false, "Pointer '" + param.name + "' escapes the function"};
        }
        if (param.isAssignedToOther) {
            return {false, "Pointer '" + param.name +
                               "' assigned to another variable"};
        }
        if (param.hasArithmetic) {
            return {false, "Pointer '" + param.name + "' has arithmetic"};
        }
    }

    for (const auto &param : func.pointerParams) {
        if (param.isPointerToPointer) {
            return {false, "Pointer '" + param.name +
                               "' is a pointer-to-pointer"};
        }
    }

    for (const auto &ptr : func.localPointers) {
        if (ptr.isPointerToPointer) {
            return {false,
                    "Local pointer '" + ptr.name + "' is a pointer-to-pointer"};
        }
        if (ptr.isStored || ptr.isReturned) {
            return {false,
                    "Local pointer '" + ptr.name + "' escapes the function"};
        }
        // Local pointers that are allocated must also be freed (exactly once)
        if (ptr.isAllocated && !ptr.isFreed) {
            return {false, "Local pointer '" + ptr.name +
                               "' is allocated but not freed"};
        }
        if (ptr.freeCount > 1) {
            return {false, "Local pointer '" + ptr.name +
                               "' is freed more than once (double-free)"};
        }
    }

    // The key check: every callee must be proven safe
    if (func.callees.empty()) {
        // No callees but has pointers — only safe if pointer usage is benign
        // This is better handled by other rules
        return {false, "Has pointers but no callees — use a more specific rule"};
    }

    for (const auto &callee : func.callees) {
        // Allow standard safe functions
        if (callee == "malloc" || callee == "calloc" || callee == "realloc" ||
            callee == "free") {
            // These are handled by stack-local-lifecycle
            continue;
        }

        auto it = allFunctions.find(callee);
        if (it == allFunctions.end()) {
            // External function not in our analysis set — UNPROVEN
            return {false, "Calls external function '" + callee +
                               "' not in analysis set"};
        }

        if (it->second.classification != FunctionInfo::SAFE) {
            return {false, "Calls unproven function '" + callee + "'"};
        }
    }

    return {true, ""};
}

} // namespace csafe
