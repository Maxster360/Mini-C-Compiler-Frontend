#ifndef MINI_C_AST_H
#define MINI_C_AST_H

#include "lexer/Token.h"
#include <memory>
#include <vector>
#include <string>
#include <iostream>

/**
 * Abstract Syntax Tree (AST) for Mini-C
 *
 * The AST is a hierarchical representation of the program's structure,
 * produced by the parser and consumed by later phases (type checking,
 * optimization, code generation). Each node stores its source location
 * for error reporting.
 *
 * Node hierarchy:
 *   ASTNode (base)
 *     ├── Expression (has a resolved type)
 *     │     ├── IntLiteral, FloatLiteral, CharLiteral, StringLiteral
 *     │     ├── Identifier
 *     │     ├── BinaryExpr, UnaryExpr
 *     │     ├── CallExpr
 *     │     └── AssignExpr
 *     ├── Statement
 *     │     ├── ExprStatement, VarDecl, Block
 *     │     ├── IfStatement, WhileStatement, ForStatement
 *     │     └── ReturnStatement
 *     ├── FuncDecl
 *     └── Program (root)
 *
 * Uses the Visitor pattern so each compiler pass (type checker, code
 * generator, optimizer) can traverse the tree without modifying nodes.
 */

// ─── Type System ──────────────────────────────────────────────────────────────

/// The primitive types supported by Mini-C
enum class Type { INT, FLOAT, CHAR, VOID };

/// Convert a Type enum to its string name
std::string typeToString(Type t);

/// Convert a TokenType keyword (INT, FLOAT, CHAR, VOID) to a Type enum
Type tokenTypeToType(TokenType tt);

// ─── Forward Declarations ─────────────────────────────────────────────────────

class IntLiteral;
class FloatLiteral;
class CharLiteral;
class StringLiteral;
class Identifier;
class BinaryExpr;
class UnaryExpr;
class CallExpr;
class AssignExpr;
class ExprStatement;
class VarDecl;
class Block;
class IfStatement;
class WhileStatement;
class ForStatement;
class ReturnStatement;
class FuncDecl;
class Program;

// ─── Visitor Interface ────────────────────────────────────────────────────────

/**
 * ASTVisitor defines the interface for tree traversal passes.
 * Each compiler phase implements this interface to process the AST.
 */
class ASTVisitor {
public:
    virtual ~ASTVisitor() = default;

    // Expressions
    virtual void visit(IntLiteral& node) = 0;
    virtual void visit(FloatLiteral& node) = 0;
    virtual void visit(CharLiteral& node) = 0;
    virtual void visit(StringLiteral& node) = 0;
    virtual void visit(Identifier& node) = 0;
    virtual void visit(BinaryExpr& node) = 0;
    virtual void visit(UnaryExpr& node) = 0;
    virtual void visit(CallExpr& node) = 0;
    virtual void visit(AssignExpr& node) = 0;

    // Statements
    virtual void visit(ExprStatement& node) = 0;
    virtual void visit(VarDecl& node) = 0;
    virtual void visit(Block& node) = 0;
    virtual void visit(IfStatement& node) = 0;
    virtual void visit(WhileStatement& node) = 0;
    virtual void visit(ForStatement& node) = 0;
    virtual void visit(ReturnStatement& node) = 0;

    // Top-level
    virtual void visit(FuncDecl& node) = 0;
    virtual void visit(Program& node) = 0;
};

// ─── Base Classes ─────────────────────────────────────────────────────────────

/// Base class for all AST nodes
class ASTNode {
public:
    int line = 0;
    int column = 0;

    virtual ~ASTNode() = default;
    virtual void accept(ASTVisitor& visitor) = 0;
    virtual void print(std::ostream& os, int indent = 0) const = 0;
};

/// Base class for expressions (nodes that produce a value)
class Expression : public ASTNode {
public:
    Type resolvedType = Type::INT; // set during type-checking phase
};

/// Base class for statements (nodes that perform actions)
class Statement : public ASTNode {};

// ─── Expression Nodes ─────────────────────────────────────────────────────────

class IntLiteral : public Expression {
public:
    int value;

    IntLiteral(int value, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class FloatLiteral : public Expression {
public:
    double value;

    FloatLiteral(double value, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class CharLiteral : public Expression {
public:
    char value;

    CharLiteral(char value, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class StringLiteral : public Expression {
public:
    std::string value;

    StringLiteral(const std::string& value, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class Identifier : public Expression {
public:
    std::string name;

    Identifier(const std::string& name, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class BinaryExpr : public Expression {
public:
    TokenType op;
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;

    BinaryExpr(TokenType op, std::unique_ptr<Expression> left,
               std::unique_ptr<Expression> right, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class UnaryExpr : public Expression {
public:
    TokenType op;
    std::unique_ptr<Expression> operand;

    UnaryExpr(TokenType op, std::unique_ptr<Expression> operand,
              int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class CallExpr : public Expression {
public:
    std::string callee;
    std::vector<std::unique_ptr<Expression>> arguments;

    CallExpr(const std::string& callee,
             std::vector<std::unique_ptr<Expression>> args, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class AssignExpr : public Expression {
public:
    std::string name;
    std::unique_ptr<Expression> value;

    AssignExpr(const std::string& name, std::unique_ptr<Expression> value,
               int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

// ─── Statement Nodes ──────────────────────────────────────────────────────────

class ExprStatement : public Statement {
public:
    std::unique_ptr<Expression> expression;

    ExprStatement(std::unique_ptr<Expression> expr, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class VarDecl : public Statement {
public:
    Type type;
    std::string name;
    std::unique_ptr<Expression> initializer; // may be nullptr

    VarDecl(Type type, const std::string& name,
            std::unique_ptr<Expression> init, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class Block : public Statement {
public:
    std::vector<std::unique_ptr<Statement>> statements;

    Block(std::vector<std::unique_ptr<Statement>> stmts, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class IfStatement : public Statement {
public:
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Statement> thenBranch;
    std::unique_ptr<Statement> elseBranch; // may be nullptr

    IfStatement(std::unique_ptr<Expression> cond,
                std::unique_ptr<Statement> thenBr,
                std::unique_ptr<Statement> elseBr, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class WhileStatement : public Statement {
public:
    std::unique_ptr<Expression> condition;
    std::unique_ptr<Statement> body;

    WhileStatement(std::unique_ptr<Expression> cond,
                   std::unique_ptr<Statement> body, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class ForStatement : public Statement {
public:
    std::unique_ptr<Statement> init;        // VarDecl or ExprStatement
    std::unique_ptr<Expression> condition;  // may be nullptr
    std::unique_ptr<Expression> increment;  // may be nullptr
    std::unique_ptr<Statement> body;

    ForStatement(std::unique_ptr<Statement> init,
                 std::unique_ptr<Expression> cond,
                 std::unique_ptr<Expression> incr,
                 std::unique_ptr<Statement> body, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

class ReturnStatement : public Statement {
public:
    std::unique_ptr<Expression> value; // may be nullptr for void functions

    ReturnStatement(std::unique_ptr<Expression> value, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

// ─── Top-Level Nodes ──────────────────────────────────────────────────────────

class FuncDecl : public ASTNode {
public:
    Type returnType;
    std::string name;
    std::vector<std::pair<Type, std::string>> parameters;
    std::unique_ptr<Block> body;

    FuncDecl(Type retType, const std::string& name,
             std::vector<std::pair<Type, std::string>> params,
             std::unique_ptr<Block> body, int line, int col);
    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

/// Root node containing all top-level declarations
class Program : public ASTNode {
public:
    std::vector<std::unique_ptr<ASTNode>> declarations; // FuncDecl or VarDecl

    void accept(ASTVisitor& visitor) override;
    void print(std::ostream& os, int indent = 0) const override;
};

#endif // MINI_C_AST_H
