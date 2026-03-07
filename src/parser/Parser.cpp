#include "parser/Parser.h"
#include <sstream>

Parser::Parser(const std::vector<Token>& tokens, const std::string& filename)
    : tokens(tokens), filename(filename), current(0) {}

// ═══════════════════════════════════════════════════════════════════════════════
// Token Utilities
// ═══════════════════════════════════════════════════════════════════════════════

const Token& Parser::peek() const {
    return tokens[current];
}

const Token& Parser::previous() const {
    return tokens[current - 1];
}

bool Parser::isAtEnd() const {
    return peek().type == TokenType::END_OF_FILE;
}

const Token& Parser::advance() {
    if (!isAtEnd()) current++;
    return previous();
}

bool Parser::check(TokenType type) const {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

const Token& Parser::expect(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    error(message);
}

void Parser::error(const std::string& message) {
    std::ostringstream oss;
    oss << filename << ":" << peek().line << ":" << peek().column
        << ": error: " << message
        << " (got '" << peek().lexeme << "')";
    throw std::runtime_error(oss.str());
}

bool Parser::isTypeKeyword() const {
    TokenType t = peek().type;
    return t == TokenType::INT || t == TokenType::FLOAT ||
           t == TokenType::CHAR || t == TokenType::VOID;
}

// ═══════════════════════════════════════════════════════════════════════════════
// Top-Level Parsing
// ═══════════════════════════════════════════════════════════════════════════════

std::unique_ptr<Program> Parser::parse() {
    auto program = std::make_unique<Program>();
    program->line = 1;
    program->column = 1;

    while (!isAtEnd()) {
        program->declarations.push_back(parseDeclaration());
    }

    return program;
}

/**
 * Parse a top-level declaration.
 * Both function declarations and global variables start with a type
 * and an identifier, so we look ahead to distinguish them:
 *   type IDENT '('  → function declaration
 *   type IDENT '='  → variable declaration with initializer
 *   type IDENT ';'  → variable declaration without initializer
 *   'extern' type IDENT '(' params ')' ';' → extern function prototype
 */
std::unique_ptr<ASTNode> Parser::parseDeclaration() {
    // Handle extern function declarations
    if (check(TokenType::EXTERN)) {
        return parseExternDecl();
    }

    if (!isTypeKeyword()) {
        error("expected type keyword at top level");
    }

    int line = peek().line;
    int col = peek().column;
    Type type = parseType();
    std::string name = expect(TokenType::IDENTIFIER, "expected identifier").lexeme;

    // Function declaration: type name '(' ...
    if (check(TokenType::LPAREN)) {
        return parseFuncDecl(type, name, line, col);
    }

    // Global variable declaration
    return parseGlobalVarDecl(type, name, line, col);
}

Type Parser::parseType() {
    Token tok = advance();
    return tokenTypeToType(tok.type);
}

/**
 * Parse an extern function declaration:
 *   'extern' type IDENT '(' params? ')' ';'
 *
 * Produces a FuncDecl with a null body to distinguish it from a
 * regular function definition. Later phases use this to emit
 * LLVM 'declare' instead of 'define'.
 */
std::unique_ptr<FuncDecl> Parser::parseExternDecl() {
    int line = peek().line;
    int col = peek().column;
    expect(TokenType::EXTERN, "expected 'extern'");

    if (!isTypeKeyword()) {
        error("expected return type after 'extern'");
    }
    Type retType = parseType();
    std::string name = expect(TokenType::IDENTIFIER,
                               "expected function name in extern declaration").lexeme;

    expect(TokenType::LPAREN, "expected '(' after extern function name");

    // Parse parameter list
    std::vector<std::pair<Type, std::string>> params;
    if (!check(TokenType::RPAREN)) {
        do {
            if (!isTypeKeyword()) error("expected parameter type");
            Type pType = parseType();
            std::string pName = expect(TokenType::IDENTIFIER,
                                        "expected parameter name").lexeme;
            params.emplace_back(pType, pName);
        } while (match(TokenType::COMMA));
    }
    expect(TokenType::RPAREN, "expected ')' after extern parameters");
    expect(TokenType::SEMICOLON, "expected ';' after extern declaration");

    // Create FuncDecl with null body to mark as extern
    return std::make_unique<FuncDecl>(retType, name, std::move(params),
                                       nullptr, line, col);
}

std::unique_ptr<FuncDecl> Parser::parseFuncDecl(Type retType,
                                                  const std::string& name,
                                                  int line, int col) {
    expect(TokenType::LPAREN, "expected '(' after function name");

    // Parse parameter list
    std::vector<std::pair<Type, std::string>> params;
    if (!check(TokenType::RPAREN)) {
        do {
            if (!isTypeKeyword()) error("expected parameter type");
            Type pType = parseType();
            std::string pName = expect(TokenType::IDENTIFIER,
                                        "expected parameter name").lexeme;
            params.emplace_back(pType, pName);
        } while (match(TokenType::COMMA));
    }
    expect(TokenType::RPAREN, "expected ')' after parameters");

    // Parse function body
    auto body = parseBlock();

    return std::make_unique<FuncDecl>(retType, name, std::move(params),
                                       std::move(body), line, col);
}

std::unique_ptr<VarDecl> Parser::parseGlobalVarDecl(Type type,
                                                      const std::string& name,
                                                      int line, int col) {
    std::unique_ptr<Expression> init = nullptr;
    if (match(TokenType::ASSIGN)) {
        init = parseExpression();
    }
    expect(TokenType::SEMICOLON, "expected ';' after variable declaration");
    return std::make_unique<VarDecl>(type, name, std::move(init), line, col);
}

// ═══════════════════════════════════════════════════════════════════════════════
// Statement Parsing
// ═══════════════════════════════════════════════════════════════════════════════

std::unique_ptr<Block> Parser::parseBlock() {
    int line = peek().line;
    int col = peek().column;
    expect(TokenType::LBRACE, "expected '{'");

    std::vector<std::unique_ptr<Statement>> stmts;
    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        stmts.push_back(parseStatement());
    }

    expect(TokenType::RBRACE, "expected '}'");
    return std::make_unique<Block>(std::move(stmts), line, col);
}

std::unique_ptr<Statement> Parser::parseStatement() {
    // Variable declaration: starts with a type keyword
    if (isTypeKeyword()) {
        int line = peek().line;
        int col = peek().column;
        Type type = parseType();
        std::string name = expect(TokenType::IDENTIFIER,
                                   "expected variable name").lexeme;
        return parseVarDecl(type, name, line, col);
    }

    if (check(TokenType::IF))     return parseIfStatement();
    if (check(TokenType::WHILE))  return parseWhileStatement();
    if (check(TokenType::FOR))    return parseForStatement();
    if (check(TokenType::RETURN)) return parseReturnStatement();
    if (check(TokenType::LBRACE)) return parseBlock();

    return parseExprStatement();
}

std::unique_ptr<VarDecl> Parser::parseVarDecl(Type type, const std::string& name,
                                                int line, int col) {
    std::unique_ptr<Expression> init = nullptr;
    if (match(TokenType::ASSIGN)) {
        init = parseExpression();
    }
    expect(TokenType::SEMICOLON, "expected ';' after variable declaration");
    return std::make_unique<VarDecl>(type, name, std::move(init), line, col);
}

std::unique_ptr<IfStatement> Parser::parseIfStatement() {
    int line = peek().line;
    int col = peek().column;
    expect(TokenType::IF, "expected 'if'");
    expect(TokenType::LPAREN, "expected '(' after 'if'");
    auto condition = parseExpression();
    expect(TokenType::RPAREN, "expected ')' after if condition");

    auto thenBranch = parseStatement();

    std::unique_ptr<Statement> elseBranch = nullptr;
    if (match(TokenType::ELSE)) {
        elseBranch = parseStatement();
    }

    return std::make_unique<IfStatement>(std::move(condition),
                                          std::move(thenBranch),
                                          std::move(elseBranch), line, col);
}

std::unique_ptr<WhileStatement> Parser::parseWhileStatement() {
    int line = peek().line;
    int col = peek().column;
    expect(TokenType::WHILE, "expected 'while'");
    expect(TokenType::LPAREN, "expected '(' after 'while'");
    auto condition = parseExpression();
    expect(TokenType::RPAREN, "expected ')' after while condition");

    auto body = parseStatement();

    return std::make_unique<WhileStatement>(std::move(condition),
                                             std::move(body), line, col);
}

std::unique_ptr<ForStatement> Parser::parseForStatement() {
    int line = peek().line;
    int col = peek().column;
    expect(TokenType::FOR, "expected 'for'");
    expect(TokenType::LPAREN, "expected '(' after 'for'");

    // Initializer: varDecl, exprStmt, or empty
    std::unique_ptr<Statement> init = nullptr;
    if (match(TokenType::SEMICOLON)) {
        // empty initializer
    } else if (isTypeKeyword()) {
        Type type = parseType();
        std::string name = expect(TokenType::IDENTIFIER,
                                   "expected variable name").lexeme;
        init = parseVarDecl(type, name, peek().line, peek().column);
    } else {
        init = parseExprStatement();
    }

    // Condition
    std::unique_ptr<Expression> condition = nullptr;
    if (!check(TokenType::SEMICOLON)) {
        condition = parseExpression();
    }
    expect(TokenType::SEMICOLON, "expected ';' after for condition");

    // Increment
    std::unique_ptr<Expression> increment = nullptr;
    if (!check(TokenType::RPAREN)) {
        increment = parseExpression();
    }
    expect(TokenType::RPAREN, "expected ')' after for clauses");

    auto body = parseStatement();

    return std::make_unique<ForStatement>(std::move(init), std::move(condition),
                                           std::move(increment), std::move(body),
                                           line, col);
}

std::unique_ptr<ReturnStatement> Parser::parseReturnStatement() {
    int line = peek().line;
    int col = peek().column;
    expect(TokenType::RETURN, "expected 'return'");

    std::unique_ptr<Expression> value = nullptr;
    if (!check(TokenType::SEMICOLON)) {
        value = parseExpression();
    }
    expect(TokenType::SEMICOLON, "expected ';' after return value");

    return std::make_unique<ReturnStatement>(std::move(value), line, col);
}

std::unique_ptr<ExprStatement> Parser::parseExprStatement() {
    int line = peek().line;
    int col = peek().column;
    auto expr = parseExpression();
    expect(TokenType::SEMICOLON, "expected ';' after expression");
    return std::make_unique<ExprStatement>(std::move(expr), line, col);
}

// ═══════════════════════════════════════════════════════════════════════════════
// Expression Parsing (Precedence Climbing)
//
// Each method handles one level of operator precedence.  Lower-precedence
// methods call higher-precedence ones, so the deepest calls bind tightest.
// ═══════════════════════════════════════════════════════════════════════════════

std::unique_ptr<Expression> Parser::parseExpression() {
    return parseAssignment();
}

/**
 * assignment → IDENTIFIER '=' assignment | logicOr
 *
 * Assignment is right-associative, so the RHS recurses into assignment.
 * We first parse the LHS as a logicOr expression, then check if the
 * next token is '='.  If so, the LHS must be a simple Identifier.
 */
std::unique_ptr<Expression> Parser::parseAssignment() {
    auto expr = parseLogicOr();

    if (match(TokenType::ASSIGN)) {
        // The LHS of assignment must be an identifier
        auto* ident = dynamic_cast<Identifier*>(expr.get());
        if (!ident) {
            error("invalid assignment target");
        }

        std::string name = ident->name;
        int line = ident->line;
        int col = ident->column;
        auto value = parseAssignment(); // right-associative

        return std::make_unique<AssignExpr>(name, std::move(value), line, col);
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parseLogicOr() {
    auto left = parseLogicAnd();

    while (match(TokenType::OR)) {
        int line = previous().line;
        int col = previous().column;
        auto right = parseLogicAnd();
        left = std::make_unique<BinaryExpr>(TokenType::OR, std::move(left),
                                             std::move(right), line, col);
    }

    return left;
}

std::unique_ptr<Expression> Parser::parseLogicAnd() {
    auto left = parseEquality();

    while (match(TokenType::AND)) {
        int line = previous().line;
        int col = previous().column;
        auto right = parseEquality();
        left = std::make_unique<BinaryExpr>(TokenType::AND, std::move(left),
                                             std::move(right), line, col);
    }

    return left;
}

std::unique_ptr<Expression> Parser::parseEquality() {
    auto left = parseComparison();

    while (check(TokenType::EQUAL) || check(TokenType::NOT_EQUAL)) {
        TokenType op = peek().type;
        int line = peek().line;
        int col = peek().column;
        advance();
        auto right = parseComparison();
        left = std::make_unique<BinaryExpr>(op, std::move(left),
                                             std::move(right), line, col);
    }

    return left;
}

std::unique_ptr<Expression> Parser::parseComparison() {
    auto left = parseAddition();

    while (check(TokenType::LESS) || check(TokenType::GREATER) ||
           check(TokenType::LESS_EQUAL) || check(TokenType::GREATER_EQUAL)) {
        TokenType op = peek().type;
        int line = peek().line;
        int col = peek().column;
        advance();
        auto right = parseAddition();
        left = std::make_unique<BinaryExpr>(op, std::move(left),
                                             std::move(right), line, col);
    }

    return left;
}

std::unique_ptr<Expression> Parser::parseAddition() {
    auto left = parseMultiplication();

    while (check(TokenType::PLUS) || check(TokenType::MINUS)) {
        TokenType op = peek().type;
        int line = peek().line;
        int col = peek().column;
        advance();
        auto right = parseMultiplication();
        left = std::make_unique<BinaryExpr>(op, std::move(left),
                                             std::move(right), line, col);
    }

    return left;
}

std::unique_ptr<Expression> Parser::parseMultiplication() {
    auto left = parseUnary();

    while (check(TokenType::STAR) || check(TokenType::SLASH) ||
           check(TokenType::PERCENT)) {
        TokenType op = peek().type;
        int line = peek().line;
        int col = peek().column;
        advance();
        auto right = parseUnary();
        left = std::make_unique<BinaryExpr>(op, std::move(left),
                                             std::move(right), line, col);
    }

    return left;
}

std::unique_ptr<Expression> Parser::parseUnary() {
    if (check(TokenType::NOT) || check(TokenType::MINUS)) {
        TokenType op = peek().type;
        int line = peek().line;
        int col = peek().column;
        advance();
        auto operand = parseUnary(); // right-recursive for chained unaries
        return std::make_unique<UnaryExpr>(op, std::move(operand), line, col);
    }

    return parsePostfix();
}

/**
 * postfix → primary ('(' arguments? ')')?
 *
 * After parsing a primary expression, check if it is followed by '(' to
 * handle function calls.  The callee must be an Identifier.
 */
std::unique_ptr<Expression> Parser::parsePostfix() {
    auto expr = parsePrimary();

    if (match(TokenType::LPAREN)) {
        // Function call
        auto* ident = dynamic_cast<Identifier*>(expr.get());
        if (!ident) {
            error("expected function name before '('");
        }

        std::string callee = ident->name;
        int line = ident->line;
        int col = ident->column;

        std::vector<std::unique_ptr<Expression>> args;
        if (!check(TokenType::RPAREN)) {
            do {
                args.push_back(parseExpression());
            } while (match(TokenType::COMMA));
        }
        expect(TokenType::RPAREN, "expected ')' after function arguments");

        return std::make_unique<CallExpr>(callee, std::move(args), line, col);
    }

    return expr;
}

std::unique_ptr<Expression> Parser::parsePrimary() {
    int line = peek().line;
    int col = peek().column;

    // Integer literal
    if (match(TokenType::INTEGER_LITERAL)) {
        int value = std::stoi(previous().lexeme);
        return std::make_unique<IntLiteral>(value, line, col);
    }

    // Float literal
    if (match(TokenType::FLOAT_LITERAL)) {
        double value = std::stod(previous().lexeme);
        return std::make_unique<FloatLiteral>(value, line, col);
    }

    // Char literal
    if (match(TokenType::CHAR_LITERAL)) {
        char value = previous().lexeme[0];
        return std::make_unique<CharLiteral>(value, line, col);
    }

    // String literal
    if (match(TokenType::STRING_LITERAL)) {
        return std::make_unique<StringLiteral>(previous().lexeme, line, col);
    }

    // Identifier (variable reference or function name)
    if (match(TokenType::IDENTIFIER)) {
        return std::make_unique<Identifier>(previous().lexeme, line, col);
    }

    // Parenthesized expression
    if (match(TokenType::LPAREN)) {
        auto expr = parseExpression();
        expect(TokenType::RPAREN, "expected ')' after expression");
        return expr;
    }

    error("expected expression");
}
