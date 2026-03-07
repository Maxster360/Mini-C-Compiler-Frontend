#include "optimizer/ConstantFolder.h"

ConstantFolder::ConstantFolder() : foldCount(0) {}

int ConstantFolder::getFoldCount() const { return foldCount; }

// ─── Main Entry Point ─────────────────────────────────────────────────────────

int ConstantFolder::fold(Program* program) {
    foldCount = 0;
    for (auto& decl : program->declarations) {
        foldDeclaration(decl.get());
    }
    return foldCount;
}

// ─── Expression Folding ──────────────────────────────────────────────────────

std::unique_ptr<Expression> ConstantFolder::foldExpression(Expression* expr) {
    // Try to fold binary expressions with constant operands
    if (auto* binary = dynamic_cast<BinaryExpr*>(expr)) {
        // First, recursively fold children
        auto foldedLeft = foldExpression(binary->left.get());
        if (foldedLeft) binary->left = std::move(foldedLeft);

        auto foldedRight = foldExpression(binary->right.get());
        if (foldedRight) binary->right = std::move(foldedRight);

        // Now check if both operands are constants
        auto* leftInt = dynamic_cast<IntLiteral*>(binary->left.get());
        auto* rightInt = dynamic_cast<IntLiteral*>(binary->right.get());
        if (leftInt && rightInt) {
            return foldBinaryInt(binary->op, leftInt->value, rightInt->value,
                                  binary->line, binary->column);
        }

        auto* leftFloat = dynamic_cast<FloatLiteral*>(binary->left.get());
        auto* rightFloat = dynamic_cast<FloatLiteral*>(binary->right.get());
        if (leftFloat && rightFloat) {
            return foldBinaryFloat(binary->op, leftFloat->value,
                                    rightFloat->value, binary->line,
                                    binary->column);
        }

        // Mixed: int and float → promote int to float, then fold
        if (leftInt && rightFloat) {
            return foldBinaryFloat(binary->op, static_cast<double>(leftInt->value),
                                    rightFloat->value, binary->line,
                                    binary->column);
        }
        if (leftFloat && rightInt) {
            return foldBinaryFloat(binary->op, leftFloat->value,
                                    static_cast<double>(rightInt->value),
                                    binary->line, binary->column);
        }
    }

    // Fold unary expressions
    if (auto* unary = dynamic_cast<UnaryExpr*>(expr)) {
        auto folded = foldExpression(unary->operand.get());
        if (folded) unary->operand = std::move(folded);

        if (auto* intOp = dynamic_cast<IntLiteral*>(unary->operand.get())) {
            if (unary->op == TokenType::MINUS) {
                foldCount++;
                return std::make_unique<IntLiteral>(-intOp->value,
                                                     unary->line, unary->column);
            }
            if (unary->op == TokenType::NOT) {
                foldCount++;
                return std::make_unique<IntLiteral>(intOp->value == 0 ? 1 : 0,
                                                     unary->line, unary->column);
            }
        }

        if (auto* floatOp = dynamic_cast<FloatLiteral*>(unary->operand.get())) {
            if (unary->op == TokenType::MINUS) {
                foldCount++;
                return std::make_unique<FloatLiteral>(-floatOp->value,
                                                       unary->line, unary->column);
            }
        }
    }

    // Fold nested expressions in function calls
    if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        for (auto& arg : call->arguments) {
            auto folded = foldExpression(arg.get());
            if (folded) arg = std::move(folded);
        }
    }

    // Fold assignment RHS
    if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        auto folded = foldExpression(assign->value.get());
        if (folded) assign->value = std::move(folded);
    }

    return nullptr; // no folding possible
}

std::unique_ptr<Expression> ConstantFolder::foldBinaryInt(
    TokenType op, int left, int right, int line, int col) {

    int result = 0;
    switch (op) {
        case TokenType::PLUS:          result = left + right; break;
        case TokenType::MINUS:         result = left - right; break;
        case TokenType::STAR:          result = left * right; break;
        case TokenType::SLASH:
            if (right == 0) return nullptr; // don't fold division by zero
            result = left / right;
            break;
        case TokenType::PERCENT:
            if (right == 0) return nullptr;
            result = left % right;
            break;
        case TokenType::EQUAL:         result = (left == right) ? 1 : 0; break;
        case TokenType::NOT_EQUAL:     result = (left != right) ? 1 : 0; break;
        case TokenType::LESS:          result = (left < right) ? 1 : 0; break;
        case TokenType::GREATER:       result = (left > right) ? 1 : 0; break;
        case TokenType::LESS_EQUAL:    result = (left <= right) ? 1 : 0; break;
        case TokenType::GREATER_EQUAL: result = (left >= right) ? 1 : 0; break;
        case TokenType::AND:           result = (left && right) ? 1 : 0; break;
        case TokenType::OR:            result = (left || right) ? 1 : 0; break;
        default: return nullptr;
    }

    foldCount++;
    return std::make_unique<IntLiteral>(result, line, col);
}

std::unique_ptr<Expression> ConstantFolder::foldBinaryFloat(
    TokenType op, double left, double right, int line, int col) {

    switch (op) {
        case TokenType::PLUS:
            foldCount++;
            return std::make_unique<FloatLiteral>(left + right, line, col);
        case TokenType::MINUS:
            foldCount++;
            return std::make_unique<FloatLiteral>(left - right, line, col);
        case TokenType::STAR:
            foldCount++;
            return std::make_unique<FloatLiteral>(left * right, line, col);
        case TokenType::SLASH:
            if (right == 0.0) return nullptr;
            foldCount++;
            return std::make_unique<FloatLiteral>(left / right, line, col);

        // Float comparisons return int
        case TokenType::EQUAL:
            foldCount++;
            return std::make_unique<IntLiteral>((left == right) ? 1 : 0, line, col);
        case TokenType::NOT_EQUAL:
            foldCount++;
            return std::make_unique<IntLiteral>((left != right) ? 1 : 0, line, col);
        case TokenType::LESS:
            foldCount++;
            return std::make_unique<IntLiteral>((left < right) ? 1 : 0, line, col);
        case TokenType::GREATER:
            foldCount++;
            return std::make_unique<IntLiteral>((left > right) ? 1 : 0, line, col);
        case TokenType::LESS_EQUAL:
            foldCount++;
            return std::make_unique<IntLiteral>((left <= right) ? 1 : 0, line, col);
        case TokenType::GREATER_EQUAL:
            foldCount++;
            return std::make_unique<IntLiteral>((left >= right) ? 1 : 0, line, col);

        default: return nullptr;
    }
}

// ─── Statement Folding ──────────────────────────────────────────────────────

void ConstantFolder::foldStatement(std::unique_ptr<Statement>& stmt) {
    if (auto* exprStmt = dynamic_cast<ExprStatement*>(stmt.get())) {
        auto folded = foldExpression(exprStmt->expression.get());
        if (folded) exprStmt->expression = std::move(folded);
    }
    else if (auto* varDecl = dynamic_cast<VarDecl*>(stmt.get())) {
        if (varDecl->initializer) {
            auto folded = foldExpression(varDecl->initializer.get());
            if (folded) varDecl->initializer = std::move(folded);
        }
    }
    else if (auto* block = dynamic_cast<Block*>(stmt.get())) {
        for (auto& s : block->statements) {
            foldStatement(s);
        }
    }
    else if (auto* ifStmt = dynamic_cast<IfStatement*>(stmt.get())) {
        auto folded = foldExpression(ifStmt->condition.get());
        if (folded) ifStmt->condition = std::move(folded);
        foldStatement(reinterpret_cast<std::unique_ptr<Statement>&>(ifStmt->thenBranch));
        if (ifStmt->elseBranch) {
            foldStatement(reinterpret_cast<std::unique_ptr<Statement>&>(ifStmt->elseBranch));
        }
    }
    else if (auto* whileStmt = dynamic_cast<WhileStatement*>(stmt.get())) {
        auto folded = foldExpression(whileStmt->condition.get());
        if (folded) whileStmt->condition = std::move(folded);
        foldStatement(reinterpret_cast<std::unique_ptr<Statement>&>(whileStmt->body));
    }
    else if (auto* forStmt = dynamic_cast<ForStatement*>(stmt.get())) {
        if (forStmt->init) foldStatement(forStmt->init);
        if (forStmt->condition) {
            auto folded = foldExpression(forStmt->condition.get());
            if (folded) forStmt->condition = std::move(folded);
        }
        if (forStmt->increment) {
            auto folded = foldExpression(forStmt->increment.get());
            if (folded) forStmt->increment = std::move(folded);
        }
        foldStatement(reinterpret_cast<std::unique_ptr<Statement>&>(forStmt->body));
    }
    else if (auto* retStmt = dynamic_cast<ReturnStatement*>(stmt.get())) {
        if (retStmt->value) {
            auto folded = foldExpression(retStmt->value.get());
            if (folded) retStmt->value = std::move(folded);
        }
    }
}

// ─── Declaration Folding ────────────────────────────────────────────────────

void ConstantFolder::foldDeclaration(ASTNode* decl) {
    if (auto* func = dynamic_cast<FuncDecl*>(decl)) {
        // Extern declarations have no body — skip
        if (!func->body) return;
        for (auto& stmt : func->body->statements) {
            foldStatement(stmt);
        }
    }
    else if (auto* var = dynamic_cast<VarDecl*>(decl)) {
        if (var->initializer) {
            auto folded = foldExpression(var->initializer.get());
            if (folded) var->initializer = std::move(folded);
        }
    }
}
