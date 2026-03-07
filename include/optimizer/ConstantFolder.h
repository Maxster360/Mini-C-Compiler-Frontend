#ifndef MINI_C_CONSTANT_FOLDER_H
#define MINI_C_CONSTANT_FOLDER_H

#include "parser/AST.h"
#include <memory>

/**
 * Constant Folding Optimization Pass
 *
 * Evaluates constant expressions at compile time, reducing the number
 * of instructions the generated code must execute at runtime.
 *
 * Examples:
 *   2 + 3        → 5       (arithmetic fold)
 *   10 > 5       → 1       (comparison fold)
 *   !0           → 1       (logical fold)
 *   -(-4)        → 4       (unary fold)
 *
 * This is an AST-level transformation: it walks the tree bottom-up
 * and replaces BinaryExpr / UnaryExpr nodes whose operands are both
 * literals with a single literal node holding the computed result.
 */
class ConstantFolder {
public:
    ConstantFolder();

    /// Run constant folding on the entire AST. Returns the number of folds.
    int fold(Program* program);

    /// Get the number of constant expressions folded
    int getFoldCount() const;

private:
    int foldCount;

    /// Recursively fold expressions. Returns a new expression if folded,
    /// or nullptr if the original should be kept.
    std::unique_ptr<Expression> foldExpression(Expression* expr);

    /// Attempt to fold a binary expression with two integer literal operands
    std::unique_ptr<Expression> foldBinaryInt(TokenType op, int left, int right,
                                               int line, int col);

    /// Attempt to fold a binary expression with two float literal operands
    std::unique_ptr<Expression> foldBinaryFloat(TokenType op, double left,
                                                 double right, int line, int col);

    /// Fold statements in a block (recurse into sub-expressions)
    void foldStatement(std::unique_ptr<Statement>& stmt);

    /// Fold all declarations in the program
    void foldDeclaration(ASTNode* decl);
};

#endif // MINI_C_CONSTANT_FOLDER_H
