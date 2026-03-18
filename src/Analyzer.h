#pragma once

#include "ASTWalker.h"
#include "CallGraph.h"
#include "rules/Rule.h"
#include <memory>
#include <string>
#include <vector>
#include <map>

namespace csafe {

class Analyzer {
public:
    explicit Analyzer(std::map<std::string, FunctionInfo> &functions);

    // Run the full analysis pipeline
    void analyze();

    const std::map<std::string, FunctionInfo> &getResults() const {
        return functions;
    }

private:
    std::map<std::string, FunctionInfo> &functions;
    std::vector<std::unique_ptr<Rule>> rules;
    CallGraphBuilder callgraph;

    void registerRules();
    void classifyFunction(FunctionInfo &func);
};

} // namespace csafe
