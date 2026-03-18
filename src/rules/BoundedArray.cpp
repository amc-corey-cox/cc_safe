#include "BoundedArray.h"

namespace csafe {

RuleResult BoundedArrayRule::check(
    const FunctionInfo &func,
    const std::map<std::string, FunctionInfo> &allFunctions) const {

    // This rule applies to functions with pointer parameters that have
    // array access and a size co-parameter
    if (func.pointerParams.empty()) {
        return {false, "No pointer parameters"};
    }

    if (func.hasPointerReturn) {
        return {false, "Function returns a pointer"};
    }

    if (!func.localPointers.empty()) {
        return {false, "Function has local pointer variables"};
    }

    bool hasArrayParam = false;
    for (const auto &param : func.pointerParams) {
        if (!param.hasArrayAccess)
            continue;

        hasArrayParam = true;

        if (param.hasArithmetic) {
            return {false, "Pointer '" + param.name + "' has arithmetic"};
        }

        if (param.isStored || param.isReturned) {
            return {false, "Pointer '" + param.name + "' is stored or returned"};
        }

        if (param.isWrittenThrough) {
            return {false, "Pointer '" + param.name + "' is written through"};
        }

        if (!param.accessBoundedBySizeParam) {
            return {false, "Pointer '" + param.name +
                               "' array access not provably bounded by size parameter"};
        }

        if (param.isPassedToFunction) {
            // Check if only passed to proven-safe functions
            for (const auto &callee : func.callees) {
                auto it = allFunctions.find(callee);
                if (it == allFunctions.end() ||
                    it->second.classification != FunctionInfo::SAFE) {
                    return {false,
                            "Pointer '" + param.name +
                                "' passed to unproven function '" + callee + "'"};
                }
            }
        }
    }

    if (!hasArrayParam) {
        return {false, "No array access patterns found"};
    }

    return {true, ""};
}

} // namespace csafe
