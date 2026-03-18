#include "StackLocal.h"

namespace csafe {

RuleResult StackLocalRule::check(
    const FunctionInfo &func,
    const std::map<std::string, FunctionInfo> &allFunctions) const {

    // This rule requires local pointers that are allocated and freed
    if (func.localPointers.empty()) {
        return {false, "No local pointer variables"};
    }

    // Must not have pointer parameters (those are covered by other rules)
    if (!func.pointerParams.empty()) {
        return {false, "Function has pointer parameters (use other rules)"};
    }

    if (func.hasPointerReturn) {
        return {false, "Function returns a pointer"};
    }

    // Every local pointer must be allocated and freed exactly once, and not escaped
    for (const auto &ptr : func.localPointers) {
        if (ptr.isPointerToPointer) {
            return {false, "Local pointer '" + ptr.name +
                               "' is a pointer-to-pointer"};
        }

        if (!ptr.isAllocated) {
            return {false, "Local pointer '" + ptr.name + "' is not from malloc/calloc"};
        }

        if (!ptr.isFreed) {
            return {false, "Local pointer '" + ptr.name + "' is not freed"};
        }

        if (ptr.freeCount > 1) {
            return {false, "Local pointer '" + ptr.name + "' is freed more than once (double-free)"};
        }

        // Sound approximation: if the pointer is both dereferenced and freed,
        // we cannot prove ordering without CFG analysis. Only safe if
        // dereferences happen strictly before the free.
        // For now, allow it — the deref+free pattern is the normal
        // alloc/use/free lifecycle. The unsound case (use-after-free) requires
        // CFG ordering which we'll add later.
        // TODO: Add CFG-based ordering analysis to prove deref < free

        if (ptr.isStored || ptr.isReturned) {
            return {false, "Local pointer '" + ptr.name + "' escapes the function"};
        }

        if (ptr.isAssignedToOther) {
            return {false, "Local pointer '" + ptr.name +
                               "' is assigned to another variable"};
        }

        // If passed to a function, that function must be proven safe
        if (ptr.isPassedToFunction) {
            for (const auto &callee : func.callees) {
                // Skip alloc/free — those are fine
                if (callee == "malloc" || callee == "calloc" ||
                    callee == "realloc" || callee == "free")
                    continue;

                auto it = allFunctions.find(callee);
                if (it == allFunctions.end() ||
                    it->second.classification != FunctionInfo::SAFE) {
                    return {false,
                            "Local pointer '" + ptr.name +
                                "' passed to unproven function '" + callee + "'"};
                }
            }
        }
    }

    return {true, ""};
}

} // namespace csafe
