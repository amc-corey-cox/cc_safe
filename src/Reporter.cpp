#include "Reporter.h"
#include <sstream>
#include <iomanip>

namespace csafe {

Reporter::Stats Reporter::computeStats() const {
    Stats s;
    for (const auto &[name, func] : functions) {
        s.total++;
        switch (func.classification) {
        case FunctionInfo::SAFE:
            s.safe++;
            break;
        case FunctionInfo::UNPROVEN:
            s.unproven++;
            break;
        case FunctionInfo::UNANALYZED:
            s.unanalyzed++;
            break;
        }
    }
    return s;
}

std::map<std::string, Reporter::Stats> Reporter::perFileStats() const {
    std::map<std::string, Stats> result;
    for (const auto &[name, func] : functions) {
        auto &s = result[func.file];
        s.total++;
        switch (func.classification) {
        case FunctionInfo::SAFE:
            s.safe++;
            break;
        case FunctionInfo::UNPROVEN:
            s.unproven++;
            break;
        case FunctionInfo::UNANALYZED:
            s.unanalyzed++;
            break;
        }
    }
    return result;
}

std::string Reporter::jsonEscape(const std::string &s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            out += c;
        }
    }
    return out;
}

std::string Reporter::jsonArray(const std::vector<std::string> &items) {
    std::ostringstream ss;
    ss << "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0)
            ss << ", ";
        ss << "\"" << jsonEscape(items[i]) << "\"";
    }
    ss << "]";
    return ss.str();
}

std::string Reporter::toJSON() const {
    std::ostringstream ss;
    auto stats = computeStats();
    auto fileStats = perFileStats();

    ss << "{\n";

    // Summary
    ss << "  \"summary\": {\n";
    ss << "    \"total\": " << stats.total << ",\n";
    ss << "    \"safe\": " << stats.safe << ",\n";
    ss << "    \"unproven\": " << stats.unproven << ",\n";
    if (stats.total > 0) {
        double pct = 100.0 * stats.safe / stats.total;
        ss << "    \"safe_percent\": " << std::fixed << std::setprecision(1) << pct << "\n";
    } else {
        ss << "    \"safe_percent\": 0.0\n";
    }
    ss << "  },\n";

    // Functions
    ss << "  \"functions\": [\n";
    size_t idx = 0;
    for (const auto &[name, func] : functions) {
        if (idx > 0)
            ss << ",\n";
        ss << "    {\n";
        ss << "      \"name\": \"" << jsonEscape(name) << "\",\n";
        ss << "      \"file\": \"" << jsonEscape(func.file) << "\",\n";
        ss << "      \"line\": " << func.line << ",\n";
        ss << "      \"classification\": \""
           << (func.classification == FunctionInfo::SAFE ? "SAFE" : "UNPROVEN")
           << "\",\n";
        ss << "      \"applied_rules\": " << jsonArray(func.appliedRules)
           << ",\n";
        ss << "      \"failure_reasons\": " << jsonArray(func.failureReasons)
           << "\n";
        ss << "    }";
        idx++;
    }
    ss << "\n  ],\n";

    // Per-file breakdown
    ss << "  \"per_file\": [\n";
    idx = 0;
    for (const auto &[file, s] : fileStats) {
        if (idx > 0)
            ss << ",\n";
        double pct = s.total > 0 ? 100.0 * s.safe / s.total : 0.0;
        ss << "    {\n";
        ss << "      \"file\": \"" << jsonEscape(file) << "\",\n";
        ss << "      \"total\": " << s.total << ",\n";
        ss << "      \"safe\": " << s.safe << ",\n";
        ss << "      \"unproven\": " << s.unproven << ",\n";
        ss << "      \"safe_percent\": " << std::fixed << std::setprecision(1) << pct << "\n";
        ss << "    }";
        idx++;
    }
    ss << "\n  ]\n";

    ss << "}\n";
    return ss.str();
}

std::string Reporter::toText() const {
    std::ostringstream ss;
    auto stats = computeStats();
    auto fileStats = perFileStats();

    ss << "csafe Analysis Report\n";
    ss << "=====================\n\n";

    // Summary
    ss << "Summary\n";
    ss << "-------\n";
    ss << "  Total functions:  " << stats.total << "\n";
    ss << "  Proven safe:      " << stats.safe << "\n";
    ss << "  Unproven:         " << stats.unproven << "\n";
    if (stats.total > 0) {
        double pct = 100.0 * stats.safe / stats.total;
        ss << "  Safety coverage:  " << std::fixed << std::setprecision(1) << pct << "%\n";
    }
    ss << "\n";

    // Safe functions
    ss << "Proven Safe Functions\n";
    ss << "---------------------\n";
    bool anySafe = false;
    for (const auto &[name, func] : functions) {
        if (func.classification == FunctionInfo::SAFE) {
            anySafe = true;
            ss << "  " << name << " (" << func.file << ":" << func.line << ")";
            if (!func.appliedRules.empty()) {
                ss << " [";
                for (size_t i = 0; i < func.appliedRules.size(); ++i) {
                    if (i > 0)
                        ss << ", ";
                    ss << func.appliedRules[i];
                }
                ss << "]";
            }
            ss << "\n";
        }
    }
    if (!anySafe)
        ss << "  (none)\n";
    ss << "\n";

    // Unproven functions
    ss << "Unproven Functions\n";
    ss << "------------------\n";
    bool anyUnproven = false;
    for (const auto &[name, func] : functions) {
        if (func.classification == FunctionInfo::UNPROVEN) {
            anyUnproven = true;
            ss << "  " << name << " (" << func.file << ":" << func.line << ")\n";
            for (const auto &reason : func.failureReasons) {
                ss << "    - " << reason << "\n";
            }
        }
    }
    if (!anyUnproven)
        ss << "  (none)\n";
    ss << "\n";

    // Per-file breakdown
    ss << "Per-File Breakdown\n";
    ss << "------------------\n";
    for (const auto &[file, s] : fileStats) {
        double pct = s.total > 0 ? 100.0 * s.safe / s.total : 0.0;
        ss << "  " << file << ": " << s.safe << "/" << s.total << " safe ("
           << std::fixed << std::setprecision(1) << pct << "%)\n";
    }

    return ss.str();
}

void Reporter::writeJSON(std::ostream &out) const { out << toJSON(); }

void Reporter::writeText(std::ostream &out) const { out << toText(); }

} // namespace csafe
