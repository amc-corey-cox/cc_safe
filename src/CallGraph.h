#pragma once

#include "ASTWalker.h"
#include <string>
#include <vector>
#include <map>
#include <set>

namespace csafe {

class CallGraphBuilder {
public:
    explicit CallGraphBuilder(std::map<std::string, FunctionInfo> &functions)
        : functions(functions) {}

    // Build adjacency lists from function callees
    void build();

    // Topological sort (leaves first). Returns function names in analysis order.
    // Functions in cycles are placed last and marked as recursive/UNPROVEN.
    std::vector<std::string> topologicalSort();

    // Get the set of functions that are part of a cycle
    const std::set<std::string> &getCyclicFunctions() const {
        return cyclicFunctions;
    }

private:
    std::map<std::string, FunctionInfo> &functions;

    // adjacency: caller -> [callees]
    std::map<std::string, std::vector<std::string>> adjacency;
    // reverse adjacency: callee -> [callers]
    std::map<std::string, std::vector<std::string>> reverseAdj;

    std::set<std::string> cyclicFunctions;

    void detectCycles();
    bool hasCycleDFS(const std::string &node,
                     std::set<std::string> &visited,
                     std::set<std::string> &inStack,
                     std::set<std::string> &cycleNodes);
};

} // namespace csafe
