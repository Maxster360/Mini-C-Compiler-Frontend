#ifndef MINI_C_DEAD_CODE_ELIMINATOR_H
#define MINI_C_DEAD_CODE_ELIMINATOR_H

#include "parser/AST.h"
#include <memory>
#include <unordered_set>

/**
 * Dead Code Elimination (DCE) Optimization Pass
 *
 * Removes code that has no effect on program output:
 *
 *   1. Unreachable code: statements after a 'return' in the same block
 *      are guaranteed never to execute and can be safely removed.
 *
 *   2. Dead branches: if an if-statement condition is a constant (e.g.,
 *      if(0) or if(1)), the dead branch can be eliminated entirely.
 *
 *   3. Trivial dead stores: variable declarations that are never
 *      referenced can be removed (simple intra-function analysis).
 *
 * This pass operates on the AST before code generation, reducing the
 * size of the generated IR and improving compile + runtime performance.
 */
class DeadCodeEliminator {
public:
    DeadCodeEliminator();

    /// Run DCE on the entire program. Returns total statements eliminated.
    int eliminate(Program* program);

    /// Get the count of eliminated statements
    int getEliminateCount() const;

private:
    int eliminateCount;

    /// Eliminate dead code in a block's statement list
    void eliminateInBlock(std::vector<std::unique_ptr<Statement>>& stmts);

    /// Eliminate dead branches in an if-statement
    void eliminateInStatement(std::unique_ptr<Statement>& stmt);

    /// Process a function declaration
    void eliminateInFunction(FuncDecl* func);

    /// Check if an expression is a constant with the given boolean truthiness
    /// Returns: 1 if constant true, 0 if constant false, -1 if not constant
    int isConstantCondition(Expression* expr);

    /// Collect all referenced variable names in a statement
    void collectReferences(Statement* stmt, std::unordered_set<std::string>& refs);

    /// Collect all referenced variable names in an expression
    void collectExprRefs(Expression* expr, std::unordered_set<std::string>& refs);
};

#endif // MINI_C_DEAD_CODE_ELIMINATOR_H
