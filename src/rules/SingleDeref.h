#pragma once

#include "Rule.h"

namespace csafe {

// Rule 2: Single-dereference read-only parameter.
// A pointer parameter dereferenced at most once, never written through,
// never assigned to another variable, never passed to another function,
// and never subjected to arithmetic, is safe.
class SingleDerefRule : public Rule {
public:
    std::string name() const override { return "single-deref-readonly"; }

    RuleResult check(const FunctionInfo &func,
                     const std::map<std::string, FunctionInfo> &allFunctions) const override;
};

} // namespace csafe
