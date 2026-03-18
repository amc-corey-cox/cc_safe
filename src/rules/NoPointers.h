#pragma once

#include "Rule.h"

namespace csafe {

// Rule 1: No pointers at all.
// If a function takes no pointer parameters, declares no pointer locals,
// and performs no pointer operations, it is trivially safe.
class NoPointersRule : public Rule {
public:
    std::string name() const override { return "no-pointers"; }

    RuleResult check(const FunctionInfo &func,
                     const std::map<std::string, FunctionInfo> &allFunctions) const override;
};

} // namespace csafe
