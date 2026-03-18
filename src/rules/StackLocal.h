#pragma once

#include "Rule.h"

namespace csafe {

// Rule 4: Stack-local lifecycle.
// A pointer allocated within the function and freed within the same function,
// not stored in any struct/global/returned, and not passed to any unproven
// function, is safe with respect to use-after-free and leaks.
class StackLocalRule : public Rule {
public:
    std::string name() const override { return "stack-local-lifecycle"; }

    RuleResult check(const FunctionInfo &func,
                     const std::map<std::string, FunctionInfo> &allFunctions) const override;
};

} // namespace csafe
