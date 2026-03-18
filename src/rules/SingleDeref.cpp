#include "SingleDeref.h"

namespace csafe {

RuleResult SingleDerefRule::check(
    const FunctionInfo &func,
    const std::map<std::string, FunctionInfo> &) const {

    // This rule only applies if the function has pointer parameters
    // and no local pointers or pointer return
    if (func.pointerParams.empty()) {
        return {false, "No pointer parameters to check"};
    }

    if (!func.localPointers.empty()) {
        return {false, "Function has local pointer variables"};
    }

    if (func.hasPointerReturn) {
        return {false, "Function returns a pointer"};
    }

    // Check every pointer parameter meets the criteria
    for (const auto &param : func.pointerParams) {
        if (param.isPointerToPointer) {
            return {false, "Pointer '" + param.name +
                               "' is a pointer-to-pointer"};
        }

        if (param.derefCount > 1) {
            return {false, "Pointer '" + param.name +
                               "' is dereferenced more than once"};
        }

        if (param.isWrittenThrough) {
            return {false,
                    "Pointer '" + param.name + "' is written through"};
        }

        if (param.isAssignedToOther) {
            return {false, "Pointer '" + param.name +
                               "' is assigned to another variable"};
        }

        if (param.isPassedToFunction) {
            return {false, "Pointer '" + param.name +
                               "' is passed to another function"};
        }

        if (param.hasArithmetic) {
            return {false,
                    "Pointer '" + param.name + "' has arithmetic operations"};
        }

        if (param.isStored) {
            return {false, "Pointer '" + param.name +
                               "' is stored in a struct or global"};
        }
    }

    return {true, ""};
}

} // namespace csafe
