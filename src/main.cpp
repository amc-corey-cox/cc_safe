#include "ASTWalker.h"
#include "Analyzer.h"
#include "Reporter.h"

#include "clang/Tooling/CommonOptionsParser.h"
#include "clang/Tooling/Tooling.h"
#include "llvm/Support/CommandLine.h"

#include <fstream>
#include <iostream>

static llvm::cl::OptionCategory csafeCategory("csafe options");

static llvm::cl::opt<std::string>
    outputJSON("json", llvm::cl::desc("Write JSON report to file"),
               llvm::cl::value_desc("filename"), llvm::cl::cat(csafeCategory));

static llvm::cl::opt<bool>
    quietMode("quiet", llvm::cl::desc("Suppress text report on stdout"),
              llvm::cl::cat(csafeCategory));

int main(int argc, const char **argv) {
    auto expectedParser = clang::tooling::CommonOptionsParser::create(
        argc, argv, csafeCategory);

    if (!expectedParser) {
        llvm::errs() << expectedParser.takeError();
        return 1;
    }

    auto &optionsParser = expectedParser.get();
    clang::tooling::ClangTool tool(optionsParser.getCompilations(),
                                   optionsParser.getSourcePathList());

    // Run AST traversal
    csafe::CSafeActionFactory factory;
    int result = tool.run(&factory);

    if (result != 0) {
        llvm::errs() << "csafe: error parsing source files\n";
        return result;
    }

    // Collect all functions
    auto functions = factory.collectAllFunctions();

    if (functions.empty()) {
        llvm::errs() << "csafe: no functions found\n";
        return 0;
    }

    // Run analysis
    csafe::Analyzer analyzer(functions);
    analyzer.analyze();

    // Generate reports
    csafe::Reporter reporter(analyzer.getResults());

    if (!quietMode) {
        reporter.writeText(std::cout);
    }

    if (!outputJSON.empty()) {
        std::ofstream jsonFile(outputJSON);
        if (!jsonFile) {
            llvm::errs() << "csafe: cannot open output file: " << outputJSON
                         << "\n";
            return 1;
        }
        reporter.writeJSON(jsonFile);
    }

    return 0;
}
