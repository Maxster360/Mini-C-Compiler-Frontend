#include "optimizer/DeadCodeEliminator.h"
#include <algorithm>

DeadCodeEliminator::DeadCodeEliminator() : eliminateCount(0) {}

int DeadCodeEliminator::getEliminateCount() const { return eliminateCount; }

int DeadCodeEliminator::eliminate(Program* program) {
    eliminateCount = 0;
    for (auto& decl : program->declarations) {
        if (auto* func = dynamic_cast<FuncDecl*>(decl.get())) {
            eliminateInFunction(func);
        }
    }
    return eliminateCount;
}

void DeadCodeEliminator::eliminateInFunction(FuncDecl* func) {
    // Extern declarations have no body — skip
    if (!func->body) return;

    // Pass 1: Collect all variable references in the function body
    std::unordered_set<std::string> refs;
    for (auto& stmt : func->body->statements) {
        collectReferences(stmt.get(), refs);
    }
    // Also count parameter names as referenced
    for (const auto& param : func->parameters) {
        refs.insert(param.second);
    }

    // Pass 2: Remove unreachable code and dead branches
    eliminateInBlock(func->body->statements);

    // Pass 3: Remove unused variable declarations (simple DCE)
    // Only remove variables with no side effects in their initializer
    auto& stmts = func->body->statements;
    auto it = stmts.begin();
    while (it != stmts.end()) {
        if (auto* varDecl = dynamic_cast<VarDecl*>(it->get())) {
            // Check if variable is never referenced (excluding its own decl)
            bool hasCall = false;
            if (varDecl->initializer) {
                // Don't remove if initializer has function calls (side effects)
                std::unordered_set<std::string> dummy;
                collectExprRefs(varDecl->initializer.get(), dummy);
                hasCall = dynamic_cast<CallExpr*>(varDecl->initializer.get()) != nullptr;
            }

            if (refs.find(varDecl->name) == refs.end() && !hasCall) {
                eliminateCount++;
                it = stmts.erase(it);
                continue;
            }
        }
        ++it;
    }
}

void DeadCodeEliminator::eliminateInBlock(
    std::vector<std::unique_ptr<Statement>>& stmts) {

    bool foundReturn = false;
    auto it = stmts.begin();

    while (it != stmts.end()) {
        // Remove anything after a return statement in the same block
        if (foundReturn) {
            eliminateCount++;
            it = stmts.erase(it);
            continue;
        }

        // Process the current statement for dead branches
        eliminateInStatement(*it);

        // Mark if this is a return statement
        if (dynamic_cast<ReturnStatement*>(it->get())) {
            foundReturn = true;
        }

        ++it;
    }
}

void DeadCodeEliminator::eliminateInStatement(std::unique_ptr<Statement>& stmt) {
    // Recurse into nested blocks
    if (auto* block = dynamic_cast<Block*>(stmt.get())) {
        eliminateInBlock(block->statements);
        return;
    }

    // Eliminate dead branches in if-statements
    if (auto* ifStmt = dynamic_cast<IfStatement*>(stmt.get())) {
        int constVal = isConstantCondition(ifStmt->condition.get());

        if (constVal == 1) {
            // Condition is always true → replace if with then-branch
            eliminateCount++;
            stmt = std::move(ifStmt->thenBranch);
            eliminateInStatement(stmt); // recurse into the replacement
            return;
        }
        if (constVal == 0) {
            // Condition is always false → replace with else-branch or nothing
            eliminateCount++;
            if (ifStmt->elseBranch) {
                stmt = std::move(ifStmt->elseBranch);
                eliminateInStatement(stmt);
            } else {
                // Replace with an empty block
                std::vector<std::unique_ptr<Statement>> empty;
                stmt = std::make_unique<Block>(std::move(empty),
                                                ifStmt->line, ifStmt->column);
            }
            return;
        }

        // Non-constant condition: recurse into both branches
        eliminateInStatement(ifStmt->thenBranch);
        if (ifStmt->elseBranch) {
            eliminateInStatement(ifStmt->elseBranch);
        }
        return;
    }

    // Recurse into while body
    if (auto* whileStmt = dynamic_cast<WhileStatement*>(stmt.get())) {
        // while(0) → eliminate the entire loop
        if (isConstantCondition(whileStmt->condition.get()) == 0) {
            eliminateCount++;
            std::vector<std::unique_ptr<Statement>> empty;
            stmt = std::make_unique<Block>(std::move(empty),
                                            whileStmt->line, whileStmt->column);
            return;
        }
        eliminateInStatement(whileStmt->body);
        return;
    }

    // Recurse into for body
    if (auto* forStmt = dynamic_cast<ForStatement*>(stmt.get())) {
        eliminateInStatement(forStmt->body);
    }
}

int DeadCodeEliminator::isConstantCondition(Expression* expr) {
    if (auto* intLit = dynamic_cast<IntLiteral*>(expr)) {
        return intLit->value != 0 ? 1 : 0;
    }
    if (auto* floatLit = dynamic_cast<FloatLiteral*>(expr)) {
        return floatLit->value != 0.0 ? 1 : 0;
    }
    return -1; // not a compile-time constant
}

// ─── Reference Collection ────────────────────────────────────────────────────

void DeadCodeEliminator::collectReferences(
    Statement* stmt, std::unordered_set<std::string>& refs) {

    if (auto* exprStmt = dynamic_cast<ExprStatement*>(stmt)) {
        collectExprRefs(exprStmt->expression.get(), refs);
    }
    else if (auto* varDecl = dynamic_cast<VarDecl*>(stmt)) {
        if (varDecl->initializer) {
            collectExprRefs(varDecl->initializer.get(), refs);
        }
    }
    else if (auto* block = dynamic_cast<Block*>(stmt)) {
        for (auto& s : block->statements) {
            collectReferences(s.get(), refs);
        }
    }
    else if (auto* ifStmt = dynamic_cast<IfStatement*>(stmt)) {
        collectExprRefs(ifStmt->condition.get(), refs);
        collectReferences(ifStmt->thenBranch.get(), refs);
        if (ifStmt->elseBranch) {
            collectReferences(ifStmt->elseBranch.get(), refs);
        }
    }
    else if (auto* whileStmt = dynamic_cast<WhileStatement*>(stmt)) {
        collectExprRefs(whileStmt->condition.get(), refs);
        collectReferences(whileStmt->body.get(), refs);
    }
    else if (auto* forStmt = dynamic_cast<ForStatement*>(stmt)) {
        if (forStmt->init) collectReferences(forStmt->init.get(), refs);
        if (forStmt->condition) collectExprRefs(forStmt->condition.get(), refs);
        if (forStmt->increment) collectExprRefs(forStmt->increment.get(), refs);
        collectReferences(forStmt->body.get(), refs);
    }
    else if (auto* retStmt = dynamic_cast<ReturnStatement*>(stmt)) {
        if (retStmt->value) collectExprRefs(retStmt->value.get(), refs);
    }
}

void DeadCodeEliminator::collectExprRefs(
    Expression* expr, std::unordered_set<std::string>& refs) {

    if (auto* ident = dynamic_cast<Identifier*>(expr)) {
        refs.insert(ident->name);
    }
    else if (auto* binary = dynamic_cast<BinaryExpr*>(expr)) {
        collectExprRefs(binary->left.get(), refs);
        collectExprRefs(binary->right.get(), refs);
    }
    else if (auto* unary = dynamic_cast<UnaryExpr*>(expr)) {
        collectExprRefs(unary->operand.get(), refs);
    }
    else if (auto* call = dynamic_cast<CallExpr*>(expr)) {
        for (auto& arg : call->arguments) {
            collectExprRefs(arg.get(), refs);
        }
    }
    else if (auto* assign = dynamic_cast<AssignExpr*>(expr)) {
        refs.insert(assign->name);
        collectExprRefs(assign->value.get(), refs);
    }
}
