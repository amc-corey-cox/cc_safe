#pragma once

#include "Rule.h"

namespace csafe {

// Rule 3: Bounded array access with co-parameter.
// A pointer parameter with a corresponding size/length parameter where
// array access indices are provably < length, the pointer is not modified,
// not stored or returned, and not passed to an unproven function.
class BoundedArrayRule : public Rule {
public:
    std::string name() const override { return "bounded-array"; }

    RuleResult check(const FunctionInfo &func,
                     const std::map<std::string, FunctionInfo> &allFunctions) const override;
};

} // namespace csafe
