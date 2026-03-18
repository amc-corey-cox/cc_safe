#include "NoPointers.h"

namespace csafe {

RuleResult NoPointersRule::check(
    const FunctionInfo &func,
    const std::map<std::string, FunctionInfo> &) const {

    if (func.hasAnyPointers()) {
        return {false, "Function uses pointers"};
    }

    if (func.hasPointerReturn) {
        return {false, "Function returns a pointer"};
    }

    return {true, ""};
}

} // namespace csafe
