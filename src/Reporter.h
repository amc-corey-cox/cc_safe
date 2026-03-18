#pragma once

#include "ASTWalker.h"
#include <map>
#include <string>
#include <ostream>

namespace csafe {

class Reporter {
public:
    explicit Reporter(const std::map<std::string, FunctionInfo> &functions)
        : functions(functions) {}

    // Generate JSON report
    std::string toJSON() const;

    // Generate human-readable text report
    std::string toText() const;

    // Write reports to files or streams
    void writeJSON(std::ostream &out) const;
    void writeText(std::ostream &out) const;

private:
    const std::map<std::string, FunctionInfo> &functions;

    struct Stats {
        int total = 0;
        int safe = 0;
        int unproven = 0;
        int unanalyzed = 0;
    };

    Stats computeStats() const;

    // Per-file breakdown
    std::map<std::string, Stats> perFileStats() const;

    // JSON helpers (manual — no external JSON library)
    static std::string jsonEscape(const std::string &s);
    static std::string jsonArray(const std::vector<std::string> &items);
};

} // namespace csafe
