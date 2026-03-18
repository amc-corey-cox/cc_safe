#include "ASTWalker.h"

#include "clang/AST/Decl.h"
#include "clang/AST/Expr.h"
#include "clang/AST/Stmt.h"
#include "clang/AST/Type.h"
#include "clang/Basic/SourceManager.h"

namespace csafe {

bool FunctionVisitor::VisitFunctionDecl(clang::FunctionDecl *decl) {
    // Only process function definitions (not declarations)
    if (!decl->hasBody())
        return true;

    // Skip system headers
    auto &sm = context.getSourceManager();
    if (sm.isInSystemHeader(decl->getLocation()))
        return true;

    FunctionInfo info;
    info.name = decl->getQualifiedNameAsString();
    info.file = sm.getFilename(decl->getLocation()).str();
    info.line = sm.getSpellingLineNumber(decl->getLocation());

    // Check return type
    info.hasPointerReturn = isPointerType(decl->getReturnType());

    // Check for varargs
    info.hasVarArgs = decl->isVariadic();

    // Extract pointer parameters
    extractPointerParams(decl, info);

    // Analyze the function body
    analyzeBody(decl, info);

    functions[info.name] = std::move(info);
    return true;
}

void FunctionVisitor::extractPointerParams(clang::FunctionDecl *decl,
                                           FunctionInfo &info) {
    for (unsigned i = 0; i < decl->getNumParams(); ++i) {
        auto *param = decl->getParamDecl(i);
        auto type = param->getType();

        if (isPointerType(type)) {
            PointerUsage pu;
            pu.name = param->getNameAsString();
            pu.declLine = context.getSourceManager()
                              .getSpellingLineNumber(param->getLocation());
            pu.isParameter = true;

            // Detect pointer-to-pointer: int **, char **, etc.
            if (type->isPointerType()) {
                auto pointee = type->getPointeeType();
                if (pointee->isPointerType() || pointee->isArrayType()) {
                    pu.isPointerToPointer = true;
                }
            }

            info.pointerParams.push_back(std::move(pu));
        }

        // Check for void pointer parameters
        if (type->isVoidPointerType()) {
            info.hasVoidPointers = true;
        }

        // Check for function pointer parameters
        if (type->isFunctionPointerType()) {
            info.hasFunctionPointers = true;
        }
    }
}

void FunctionVisitor::analyzeBody(clang::FunctionDecl *decl,
                                  FunctionInfo &info) {
    if (!decl->hasBody())
        return;
    analyzeStmt(decl->getBody(), info, decl);
}

void FunctionVisitor::analyzeStmt(clang::Stmt *stmt, FunctionInfo &info,
                                  clang::FunctionDecl *enclosing) {
    if (!stmt)
        return;

    if (auto *ds = clang::dyn_cast<clang::DeclStmt>(stmt)) {
        analyzeDeclStmt(ds, info);
    } else if (auto *call = clang::dyn_cast<clang::CallExpr>(stmt)) {
        analyzeCallExpr(call, info);
        // Also analyze call arguments
        for (unsigned i = 0; i < call->getNumArgs(); ++i) {
            analyzeExpr(call->getArg(i), info, enclosing);
        }
    } else if (auto *unary = clang::dyn_cast<clang::UnaryOperator>(stmt)) {
        analyzeUnaryOp(unary, info);
    } else if (auto *binary = clang::dyn_cast<clang::BinaryOperator>(stmt)) {
        analyzeBinaryOp(binary, info);
    } else if (auto *arr = clang::dyn_cast<clang::ArraySubscriptExpr>(stmt)) {
        analyzeArraySubscript(arr, info, enclosing);
    } else if (auto *ret = clang::dyn_cast<clang::ReturnStmt>(stmt)) {
        analyzeReturnStmt(ret, info);
    } else if (clang::isa<clang::GotoStmt>(stmt) ||
               clang::isa<clang::IndirectGotoStmt>(stmt)) {
        info.hasGoto = true;
    }

    // Check for setjmp/longjmp — look for calls to these functions
    if (auto *call = clang::dyn_cast<clang::CallExpr>(stmt)) {
        if (auto *callee = call->getDirectCallee()) {
            std::string calleeName = callee->getNameAsString();
            if (calleeName == "setjmp" || calleeName == "_setjmp" ||
                calleeName == "longjmp" || calleeName == "_longjmp" ||
                calleeName == "sigsetjmp" || calleeName == "siglongjmp") {
                info.hasSetjmp = true;
            }
            if (calleeName == "signal" || calleeName == "sigaction") {
                info.hasSignalHandler = true;
            }
        }
    }

    // Recurse into children
    for (auto *child : stmt->children()) {
        if (child) {
            analyzeStmt(child, info, enclosing);
        }
    }
}

void FunctionVisitor::analyzeExpr(clang::Expr *expr, FunctionInfo &info,
                                  clang::FunctionDecl *enclosing) {
    if (!expr)
        return;

    // Check if a pointer is being passed to a function call
    if (auto *ref = clang::dyn_cast<clang::DeclRefExpr>(expr->IgnoreParenCasts())) {
        std::string refName = ref->getDecl()->getNameAsString();
        if (auto *pu = findPointer(info, refName)) {
            pu->isPassedToFunction = true;
        }
    }
}

void FunctionVisitor::analyzeCallExpr(clang::CallExpr *call,
                                      FunctionInfo &info) {
    auto *callee = call->getDirectCallee();
    if (!callee) {
        // Indirect call through function pointer
        info.hasFunctionPointers = true;
        return;
    }

    std::string calleeName = callee->getNameAsString();

    // Track callees
    if (std::find(info.callees.begin(), info.callees.end(), calleeName) ==
        info.callees.end()) {
        info.callees.push_back(calleeName);
    }

    // Check for allocation functions
    if (isAllocFunction(calleeName)) {
        // Check if result is assigned to a pointer variable
        // This is handled in analyzeBinaryOp when we see ptr = malloc(...)
    }

    // Check for free functions
    if (isFreeFunction(calleeName) && call->getNumArgs() > 0) {
        std::string argName = getDeclRefName(call->getArg(0));
        if (!argName.empty()) {
            if (auto *pu = findPointer(info, argName)) {
                // If already freed, this is a double-free
                if (pu->isFreed) {
                    pu->freeCount++;
                }
                pu->isFreed = true;
                pu->freeCount++;
            }
        }
    }

    // Check if any pointer is passed as argument
    for (unsigned i = 0; i < call->getNumArgs(); ++i) {
        std::string argName = getDeclRefName(call->getArg(i));
        if (!argName.empty()) {
            if (auto *pu = findPointer(info, argName)) {
                pu->isPassedToFunction = true;
            }
        }
    }
}

void FunctionVisitor::analyzeDeclStmt(clang::DeclStmt *ds,
                                      FunctionInfo &info) {
    for (auto *d : ds->decls()) {
        if (auto *var = clang::dyn_cast<clang::VarDecl>(d)) {
            auto type = var->getType();

            if (isPointerType(type)) {
                PointerUsage pu;
                pu.name = var->getNameAsString();
                pu.declLine = context.getSourceManager()
                                  .getSpellingLineNumber(var->getLocation());
                pu.isParameter = false;

                // Check for void pointers
                if (type->isVoidPointerType()) {
                    info.hasVoidPointers = true;
                }

                // Check for function pointers
                if (type->isFunctionPointerType()) {
                    info.hasFunctionPointers = true;
                }

                // Check if initialized with malloc/calloc
                if (var->hasInit()) {
                    if (auto *call = clang::dyn_cast<clang::CallExpr>(
                            var->getInit()->IgnoreParenCasts())) {
                        if (auto *callee = call->getDirectCallee()) {
                            if (isAllocFunction(callee->getNameAsString())) {
                                pu.isAllocated = true;
                            }
                        }
                    }
                }

                info.localPointers.push_back(std::move(pu));
            }
        }
    }
}

void FunctionVisitor::analyzeUnaryOp(clang::UnaryOperator *op,
                                     FunctionInfo &info) {
    if (op->getOpcode() == clang::UO_Deref) {
        // Pointer dereference: *ptr
        std::string name = getDeclRefName(op->getSubExpr());
        if (!name.empty()) {
            if (auto *pu = findPointer(info, name)) {
                pu->derefCount++;
            }
        }
    } else if (op->getOpcode() == clang::UO_AddrOf) {
        // Address-of is fine, not a pointer concern itself
    }
}

void FunctionVisitor::analyzeBinaryOp(clang::BinaryOperator *op,
                                      FunctionInfo &info) {
    // Detect pointer arithmetic: ptr + n, ptr - n, n + ptr
    if (op->getOpcode() == clang::BO_Add || op->getOpcode() == clang::BO_Sub) {
        auto *lhs = op->getLHS()->IgnoreParenCasts();
        auto *rhs = op->getRHS()->IgnoreParenCasts();
        // If either side is a pointer, the other is arithmetic on it
        for (auto *side : {lhs, rhs}) {
            std::string name = getDeclRefName(side);
            if (!name.empty()) {
                if (auto *pu = findPointer(info, name)) {
                    if (isPointerType(side->getType())) {
                        pu->hasArithmetic = true;
                    }
                }
            }
        }
    }

    if (!op->isAssignmentOp())
        return;

    auto *lhs = op->getLHS()->IgnoreParenCasts();
    auto *rhs = op->getRHS()->IgnoreParenCasts();

    // Check if writing through a pointer: *ptr = value
    if (auto *unary = clang::dyn_cast<clang::UnaryOperator>(lhs)) {
        if (unary->getOpcode() == clang::UO_Deref) {
            std::string name = getDeclRefName(unary->getSubExpr());
            if (!name.empty()) {
                if (auto *pu = findPointer(info, name)) {
                    pu->isWrittenThrough = true;
                }
            }
        }
    }

    // Check if assigning a pointer to another variable
    std::string lhsName = getDeclRefName(lhs);
    std::string rhsName = getDeclRefName(rhs);

    if (!rhsName.empty()) {
        if (auto *pu = findPointer(info, rhsName)) {
            // The pointer is being assigned to something else
            if (lhsName != rhsName) {
                pu->isAssignedToOther = true;
            }
        }
    }

    // Check if a pointer is being assigned from malloc
    if (!lhsName.empty()) {
        if (auto *call = clang::dyn_cast<clang::CallExpr>(rhs)) {
            if (auto *callee = call->getDirectCallee()) {
                if (isAllocFunction(callee->getNameAsString())) {
                    if (auto *pu = findPointer(info, lhsName)) {
                        pu->isAllocated = true;
                    }
                }
            }
        }
    }

    // Check for pointer arithmetic in assignment: ptr += n, etc.
    if (op->isCompoundAssignmentOp()) {
        if (!lhsName.empty()) {
            if (auto *pu = findPointer(info, lhsName)) {
                if (pu->isParameter || !pu->isParameter) {
                    // Any compound assignment on a pointer = arithmetic
                    auto lhsType = op->getLHS()->getType();
                    if (isPointerType(lhsType)) {
                        pu->hasArithmetic = true;
                    }
                }
            }
        }
    }
}

void FunctionVisitor::analyzeArraySubscript(clang::ArraySubscriptExpr *arr,
                                            FunctionInfo &info,
                                            clang::FunctionDecl *enclosing) {
    auto *base = arr->getBase()->IgnoreParenCasts();
    std::string baseName = getDeclRefName(base);

    if (!baseName.empty()) {
        if (auto *pu = findPointer(info, baseName)) {
            pu->hasArrayAccess = true;
            pu->derefCount++;

            // Check if the index uses a size co-parameter
            auto *idx = arr->getIdx()->IgnoreParenCasts();
            if (auto *ref = clang::dyn_cast<clang::DeclRefExpr>(idx)) {
                // Direct index by a variable — check if it's a parameter
                if (auto *parm = clang::dyn_cast<clang::ParmVarDecl>(ref->getDecl())) {
                    // Index is directly a parameter — might be bounded
                    // We need loop analysis to prove boundedness
                }
            }
        }
    }
}

void FunctionVisitor::analyzeReturnStmt(clang::ReturnStmt *ret,
                                        FunctionInfo &info) {
    if (!ret->getRetValue())
        return;

    std::string name = getDeclRefName(ret->getRetValue());
    if (!name.empty()) {
        if (auto *pu = findPointer(info, name)) {
            pu->isReturned = true;
            pu->isStored = true;
        }
    }
}

PointerUsage *FunctionVisitor::findPointer(FunctionInfo &info,
                                           const std::string &name) {
    for (auto &pu : info.pointerParams) {
        if (pu.name == name)
            return &pu;
    }
    for (auto &pu : info.localPointers) {
        if (pu.name == name)
            return &pu;
    }
    return nullptr;
}

bool FunctionVisitor::isPointerType(clang::QualType type) const {
    return type->isPointerType() || type->isArrayType();
}

bool FunctionVisitor::isAllocFunction(const std::string &name) const {
    return name == "malloc" || name == "calloc" || name == "realloc" ||
           name == "aligned_alloc";
}

bool FunctionVisitor::isFreeFunction(const std::string &name) const {
    return name == "free";
}

std::string FunctionVisitor::getDeclRefName(clang::Expr *expr) const {
    if (!expr)
        return "";
    expr = expr->IgnoreParenCasts();
    if (auto *ref = clang::dyn_cast<clang::DeclRefExpr>(expr)) {
        return ref->getDecl()->getNameAsString();
    }
    return "";
}

} // namespace csafe
