#pragma once

#include <string>
#include <vector>
#include <map>

#include "clang/AST/ASTConsumer.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/Tooling/Tooling.h"

namespace csafe {

struct PointerUsage {
    std::string name;
    unsigned declLine = 0;
    bool isParameter = false;

    int derefCount = 0;
    bool isWrittenThrough = false;
    bool isAssignedToOther = false;
    bool isPassedToFunction = false;
    bool hasArithmetic = false;
    bool isStored = false;       // stored in struct, global, or returned
    bool isReturned = false;

    // Allocation tracking
    bool isAllocated = false;    // malloc/calloc/realloc
    bool isFreed = false;
    int freeCount = 0;
    bool isUsedAfterFree = false;
    bool isPassedToUnproven = false;
    bool isPointerToPointer = false;

    // Bounded array analysis
    bool hasArrayAccess = false;
    std::string sizeParamName;   // co-parameter used as bound
    bool accessBoundedBySizeParam = false;
};

struct FunctionInfo {
    std::string name;
    std::string file;
    unsigned line = 0;

    std::vector<PointerUsage> pointerParams;
    std::vector<PointerUsage> localPointers;
    std::vector<std::string> callees;

    bool hasPointerReturn = false;
    bool isRecursive = false;
    bool hasVarArgs = false;
    bool hasFunctionPointers = false;
    bool hasVoidPointers = false;
    bool hasSetjmp = false;
    bool hasSignalHandler = false;
    bool hasGoto = false;

    // Classification (filled in by Analyzer)
    enum Classification { UNANALYZED, SAFE, UNPROVEN };
    Classification classification = UNANALYZED;
    std::vector<std::string> appliedRules;
    std::vector<std::string> failureReasons;

    bool hasAnyPointers() const {
        return !pointerParams.empty() || !localPointers.empty() ||
               hasPointerReturn || hasFunctionPointers || hasVoidPointers;
    }
};

class FunctionVisitor : public clang::RecursiveASTVisitor<FunctionVisitor> {
public:
    explicit FunctionVisitor(clang::ASTContext &ctx) : context(ctx) {}

    bool VisitFunctionDecl(clang::FunctionDecl *decl);

    const std::map<std::string, FunctionInfo> &getFunctions() const {
        return functions;
    }

private:
    clang::ASTContext &context;
    std::map<std::string, FunctionInfo> functions;

    void extractPointerParams(clang::FunctionDecl *decl, FunctionInfo &info);
    void analyzeBody(clang::FunctionDecl *decl, FunctionInfo &info);
    void analyzeStmt(clang::Stmt *stmt, FunctionInfo &info,
                     clang::FunctionDecl *enclosing);
    void analyzeExpr(clang::Expr *expr, FunctionInfo &info,
                     clang::FunctionDecl *enclosing);
    void analyzeCallExpr(clang::CallExpr *call, FunctionInfo &info);
    void analyzeDeclStmt(clang::DeclStmt *ds, FunctionInfo &info);
    void analyzeUnaryOp(clang::UnaryOperator *op, FunctionInfo &info);
    void analyzeBinaryOp(clang::BinaryOperator *op, FunctionInfo &info);
    void analyzeArraySubscript(clang::ArraySubscriptExpr *arr, FunctionInfo &info,
                               clang::FunctionDecl *enclosing);
    void analyzeReturnStmt(clang::ReturnStmt *ret, FunctionInfo &info);

    PointerUsage *findPointer(FunctionInfo &info, const std::string &name);
    bool isPointerType(clang::QualType type) const;
    bool isAllocFunction(const std::string &name) const;
    bool isFreeFunction(const std::string &name) const;
    std::string getDeclRefName(clang::Expr *expr) const;
};

class CSafeASTConsumer : public clang::ASTConsumer {
public:
    CSafeASTConsumer(clang::ASTContext &ctx,
                     std::map<std::string, FunctionInfo> &results)
        : visitor(ctx), results(results) {}

    void HandleTranslationUnit(clang::ASTContext &ctx) override {
        visitor.TraverseDecl(ctx.getTranslationUnitDecl());
        // Copy results into shared map before this consumer is destroyed
        for (auto &[name, info] : visitor.getFunctions()) {
            results[name] = info;
        }
    }

private:
    FunctionVisitor visitor;
    std::map<std::string, FunctionInfo> &results;
};

class CSafeFrontendAction : public clang::ASTFrontendAction {
public:
    explicit CSafeFrontendAction(std::map<std::string, FunctionInfo> &results)
        : results(results) {}

    std::unique_ptr<clang::ASTConsumer>
    CreateASTConsumer(clang::CompilerInstance &ci, llvm::StringRef file) override {
        return std::make_unique<CSafeASTConsumer>(ci.getASTContext(), results);
    }

private:
    std::map<std::string, FunctionInfo> &results;
};

// Factory that collects results across translation units
class CSafeActionFactory : public clang::tooling::FrontendActionFactory {
public:
    std::unique_ptr<clang::FrontendAction> create() override {
        return std::make_unique<CSafeFrontendAction>(functions);
    }

    std::map<std::string, FunctionInfo> &collectAllFunctions() {
        return functions;
    }

private:
    std::map<std::string, FunctionInfo> functions;
};

} // namespace csafe
