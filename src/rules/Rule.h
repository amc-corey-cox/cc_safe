#pragma once

#include "../ASTWalker.h"
#include <string>
#include <map>

namespace csafe {

// Result of applying a rule to a function
struct RuleResult {
    bool proven = false;
    std::string reason;  // explanation if not proven
};

class Rule {
public:
    virtual ~Rule() = default;

    // Human-readable name of this rule
    virtual std::string name() const = 0;

    // Check whether this rule can prove the function safe.
    // The functions map is provided for callee-safety lookups.
    virtual RuleResult check(const FunctionInfo &func,
                             const std::map<std::string, FunctionInfo> &allFunctions) const = 0;
};

} // namespace csafe
