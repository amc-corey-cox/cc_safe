#pragma once

#include "Rule.h"

namespace csafe {

// Rule 5: Callee safety propagation.
// A function that passes pointers only to functions already proven safe
// is itself safer. This is the upward propagation rule.
class CalleePropagationRule : public Rule {
public:
    std::string name() const override { return "callee-propagation"; }

    RuleResult check(const FunctionInfo &func,
                     const std::map<std::string, FunctionInfo> &allFunctions) const override;
};

} // namespace csafe
