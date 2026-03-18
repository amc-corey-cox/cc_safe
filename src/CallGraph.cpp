#include "CallGraph.h"
#include <algorithm>
#include <queue>

namespace csafe {

void CallGraphBuilder::build() {
    adjacency.clear();
    reverseAdj.clear();

    for (auto &[name, info] : functions) {
        adjacency[name] = {};
        for (const auto &callee : info.callees) {
            // Only track callees that are in our function set
            if (functions.count(callee)) {
                adjacency[name].push_back(callee);
                reverseAdj[callee].push_back(name);
            }
        }
    }

    detectCycles();
}

void CallGraphBuilder::detectCycles() {
    cyclicFunctions.clear();
    std::set<std::string> visited;
    std::set<std::string> inStack;

    for (auto &[name, _] : functions) {
        if (!visited.count(name)) {
            hasCycleDFS(name, visited, inStack, cyclicFunctions);
        }
    }

    // Mark cyclic functions as recursive
    for (const auto &name : cyclicFunctions) {
        if (functions.count(name)) {
            functions[name].isRecursive = true;
        }
    }
}

bool CallGraphBuilder::hasCycleDFS(const std::string &node,
                                   std::set<std::string> &visited,
                                   std::set<std::string> &inStack,
                                   std::set<std::string> &cycleNodes) {
    visited.insert(node);
    inStack.insert(node);

    bool foundCycle = false;

    if (adjacency.count(node)) {
        for (const auto &neighbor : adjacency[node]) {
            if (!visited.count(neighbor)) {
                if (hasCycleDFS(neighbor, visited, inStack, cycleNodes)) {
                    foundCycle = true;
                }
            } else if (inStack.count(neighbor)) {
                // Found a cycle — mark all nodes in the current stack
                cycleNodes.insert(neighbor);
                cycleNodes.insert(node);
                foundCycle = true;
            }
        }
    }

    if (foundCycle) {
        cycleNodes.insert(node);
    }

    inStack.erase(node);
    return foundCycle;
}

std::vector<std::string> CallGraphBuilder::topologicalSort() {
    // Kahn's algorithm — produces leaves first
    std::map<std::string, int> inDegree;

    for (auto &[name, _] : functions) {
        inDegree[name] = 0;
    }

    for (auto &[caller, callees] : adjacency) {
        for (const auto &callee : callees) {
            if (inDegree.count(callee)) {
                inDegree[callee]++;
            }
        }
    }

    // Note: for bottom-up analysis, we want leaves first.
    // In our callgraph, edges go caller -> callee.
    // Leaves (functions that call nothing analyzed) have out-degree 0,
    // but Kahn's works on in-degree.
    // We need reverse topo order: process callees before callers.
    // So we use the reverse graph.

    // Recompute in-degree on reverse graph
    std::map<std::string, int> revInDegree;
    for (auto &[name, _] : functions) {
        revInDegree[name] = 0;
    }
    for (auto &[callee, callers] : reverseAdj) {
        for (const auto &caller : callers) {
            if (revInDegree.count(caller)) {
                revInDegree[caller]++;
            }
        }
    }

    // Actually, simpler: we want to process in dependency order.
    // A function should be processed after all its callees.
    // So we want: for edge caller->callee, callee comes before caller.
    // This is just reverse topological order of the graph.
    // OR: topological order of the reversed graph.
    // Let's just do Kahn's on the original graph and reverse the result.

    std::queue<std::string> q;
    for (auto &[name, deg] : inDegree) {
        if (deg == 0 && !cyclicFunctions.count(name)) {
            q.push(name);
        }
    }

    std::vector<std::string> order;

    while (!q.empty()) {
        auto node = q.front();
        q.pop();
        order.push_back(node);

        if (adjacency.count(node)) {
            for (const auto &neighbor : adjacency[node]) {
                if (cyclicFunctions.count(neighbor))
                    continue;
                inDegree[neighbor]--;
                if (inDegree[neighbor] == 0) {
                    q.push(neighbor);
                }
            }
        }
    }

    // Reverse: we want callees (leaves) first
    std::reverse(order.begin(), order.end());

    // Append cyclic functions at the end (they'll be UNPROVEN)
    for (const auto &name : cyclicFunctions) {
        order.push_back(name);
    }

    return order;
}

} // namespace csafe
