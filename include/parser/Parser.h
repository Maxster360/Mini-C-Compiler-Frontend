#ifndef MINI_C_PARSER_H
#define MINI_C_PARSER_H

#include "lexer/Token.h"
#include "parser/AST.h"
#include <vector>
#include <memory>
#include <string>
#include <stdexcept>

/**
 * Recursive-Descent Parser for Mini-C
 *
 * Consumes a token stream from the lexer and builds an AST.
 * The parser implements a standard recursive-descent strategy where
 * each grammar production maps to a parsing method. Operator precedence
 * is encoded in the call hierarchy (lower-precedence rules call into
 * higher-precedence rules).
 *
 * Grammar (EBNF):
 *   program        → declaration* EOF
 *   declaration    → funDecl | varDecl
 *   funDecl        → type IDENT '(' params? ')' block
 *   varDecl        → type IDENT ('=' expr)? ';'
 *   block          → '{' statement* '}'
 *   statement      → ifStmt | whileStmt | forStmt | returnStmt
 *                   | block | varDecl | exprStmt
 *   ifStmt         → 'if' '(' expr ')' stmt ('else' stmt)?
 *   whileStmt      → 'while' '(' expr ')' stmt
 *   forStmt        → 'for' '(' init? ';' expr? ';' expr? ')' stmt
 *   returnStmt     → 'return' expr? ';'
 *   exprStmt       → expr ';'
 *
 * Expression precedence (lowest to highest):
 *   assignment  →  ||  →  &&  →  == !=  →  < > <= >=
 *   →  + -  →  * / %  →  unary (! -)  →  postfix (call)  →  primary
 */
class Parser {
public:
    /**
     * Create a parser for the given token stream.
     * @param tokens   Token list produced by the Lexer
     * @param filename Source file name for error messages
     */
    Parser(const std::vector<Token>& tokens, const std::string& filename);

    /// Parse the full program and return the AST root
    std::unique_ptr<Program> parse();

private:
    std::vector<Token> tokens;
    std::string filename;
    size_t current;  // index of the next token to consume

    // ── Token utilities ───────────────────────────────────────────────────

    /// Return the current token without consuming it
    const Token& peek() const;

    /// Return the previous (most recently consumed) token
    const Token& previous() const;

    /// True if we have reached END_OF_FILE
    bool isAtEnd() const;

    /// Consume the current token and return it
    const Token& advance();

    /// True if the current token has the given type
    bool check(TokenType type) const;

    /// If current token matches any of the given types, consume and return true
    bool match(TokenType type);

    /// Consume the current token if it matches; otherwise throw an error
    const Token& expect(TokenType type, const std::string& message);

    /// Report a parse error at the current token
    [[noreturn]] void error(const std::string& message);

    /// True if the current token is a type keyword (int, float, char, void)
    bool isTypeKeyword() const;

    // ── Declarations ──────────────────────────────────────────────────────

    std::unique_ptr<ASTNode> parseDeclaration();
    Type parseType();
    std::unique_ptr<FuncDecl> parseExternDecl();
    std::unique_ptr<FuncDecl> parseFuncDecl(Type retType, const std::string& name,
                                             int line, int col);
    std::unique_ptr<VarDecl> parseGlobalVarDecl(Type type, const std::string& name,
                                                 int line, int col);

    // ── Statements ────────────────────────────────────────────────────────

    std::unique_ptr<Statement> parseStatement();
    std::unique_ptr<Block> parseBlock();
    std::unique_ptr<IfStatement> parseIfStatement();
    std::unique_ptr<WhileStatement> parseWhileStatement();
    std::unique_ptr<ForStatement> parseForStatement();
    std::unique_ptr<ReturnStatement> parseReturnStatement();
    std::unique_ptr<VarDecl> parseVarDecl(Type type, const std::string& name,
                                           int line, int col);
    std::unique_ptr<ExprStatement> parseExprStatement();

    // ── Expressions (ordered by increasing precedence) ────────────────────

    std::unique_ptr<Expression> parseExpression();
    std::unique_ptr<Expression> parseAssignment();
    std::unique_ptr<Expression> parseLogicOr();
    std::unique_ptr<Expression> parseLogicAnd();
    std::unique_ptr<Expression> parseEquality();
    std::unique_ptr<Expression> parseComparison();
    std::unique_ptr<Expression> parseAddition();
    std::unique_ptr<Expression> parseMultiplication();
    std::unique_ptr<Expression> parseUnary();
    std::unique_ptr<Expression> parsePostfix();
    std::unique_ptr<Expression> parsePrimary();
};

#endif // MINI_C_PARSER_H
