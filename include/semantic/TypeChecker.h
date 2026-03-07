#ifndef MINI_C_TYPE_CHECKER_H
#define MINI_C_TYPE_CHECKER_H

#include "parser/AST.h"
#include "semantic/SymbolTable.h"
#include <string>
#include <vector>

/**
 * Type Checker for Mini-C
 *
 * Performs semantic analysis on the AST:
 *   1. Resolves variable and function references via the symbol table
 *   2. Checks type compatibility of operators and assignments
 *   3. Validates function call arity and argument types
 *   4. Ensures return statements match their function's return type
 *   5. Sets the 'resolvedType' field on every Expression node
 *
 * Type promotion rules:
 *   - char can implicitly promote to int
 *   - int can implicitly promote to float
 *   - Arithmetic on mixed int/float produces float
 *
 * Errors are collected in an error list and reported after traversal.
 */
class TypeChecker : public ASTVisitor {
public:
    TypeChecker();

    /// Run type checking on the entire program. Returns true if no errors.
    bool check(Program* program);

    /// Get the list of collected error messages
    const std::vector<std::string>& getErrors() const;

    // ── ASTVisitor interface ─────────────────────────────────────────────

    void visit(IntLiteral& node) override;
    void visit(FloatLiteral& node) override;
    void visit(CharLiteral& node) override;
    void visit(StringLiteral& node) override;
    void visit(Identifier& node) override;
    void visit(BinaryExpr& node) override;
    void visit(UnaryExpr& node) override;
    void visit(CallExpr& node) override;
    void visit(AssignExpr& node) override;

    void visit(ExprStatement& node) override;
    void visit(VarDecl& node) override;
    void visit(Block& node) override;
    void visit(IfStatement& node) override;
    void visit(WhileStatement& node) override;
    void visit(ForStatement& node) override;
    void visit(ReturnStatement& node) override;

    void visit(FuncDecl& node) override;
    void visit(Program& node) override;

private:
    SymbolTable symbols;
    std::vector<std::string> errors;
    Type currentFunctionReturnType; // tracks the enclosing function's return type

    /// Report a semantic error at the given source location
    void reportError(int line, int col, const std::string& message);

    /// Promote a type for arithmetic: char→int, int→float when mixed
    Type promoteArithmetic(Type left, Type right);

    /// Check if 'from' type is assignable to 'to' type
    bool isAssignable(Type to, Type from) const;
};

#endif // MINI_C_TYPE_CHECKER_H
