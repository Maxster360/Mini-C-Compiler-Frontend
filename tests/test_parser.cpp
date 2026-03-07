#include "test_main.h"
#include "lexer/Lexer.h"
#include "parser/Parser.h"
#include <sstream>

// ── Helper: parse source code and return the AST ─────────────────────────────

static std::unique_ptr<Program> parse(const std::string& src) {
    Lexer lexer(src, "test.mc");
    auto tokens = lexer.tokenize();
    Parser parser(tokens, "test.mc");
    return parser.parse();
}

static std::string getAST(const std::string& src) {
    auto ast = parse(src);
    std::ostringstream oss;
    ast->print(oss);
    return oss.str();
}

// ── Basic Declaration Tests ──────────────────────────────────────────────────

TEST(ParseEmptyFunction) {
    auto ast = parse("void main() {}");
    ASSERT_EQ(ast->declarations.size(), (size_t)1);
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    ASSERT_TRUE(func != nullptr);
    ASSERT_EQ(func->name, "main");
    ASSERT_EQ(func->returnType, Type::VOID);
    ASSERT_EQ(func->parameters.size(), (size_t)0);
}

TEST(ParseFunctionWithParams) {
    auto ast = parse("int add(int a, int b) { return a; }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    ASSERT_TRUE(func != nullptr);
    ASSERT_EQ(func->name, "add");
    ASSERT_EQ(func->returnType, Type::INT);
    ASSERT_EQ(func->parameters.size(), (size_t)2);
    ASSERT_EQ(func->parameters[0].first, Type::INT);
    ASSERT_EQ(func->parameters[0].second, "a");
}

TEST(ParseGlobalVariable) {
    auto ast = parse("int x = 5; int main() { return 0; }");
    // First declaration should be a VarDecl (wrapped as ASTNode)
    // Note: global vars are ASTNodes at top level
    ASSERT_EQ(ast->declarations.size(), (size_t)2);
}

// ── Statement Tests ──────────────────────────────────────────────────────────

TEST(ParseIfStatement) {
    auto ast = parse("void main() { if (x > 0) { return; } }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    ASSERT_TRUE(func != nullptr);
    auto* ifStmt = dynamic_cast<IfStatement*>(func->body->statements[0].get());
    ASSERT_TRUE(ifStmt != nullptr);
    ASSERT_TRUE(ifStmt->elseBranch == nullptr);
}

TEST(ParseIfElse) {
    auto ast = parse("void main() { if (1) { return; } else { return; } }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* ifStmt = dynamic_cast<IfStatement*>(func->body->statements[0].get());
    ASSERT_TRUE(ifStmt != nullptr);
    ASSERT_TRUE(ifStmt->elseBranch != nullptr);
}

TEST(ParseWhileLoop) {
    auto ast = parse("void main() { while (1) { return; } }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* whileStmt = dynamic_cast<WhileStatement*>(func->body->statements[0].get());
    ASSERT_TRUE(whileStmt != nullptr);
}

TEST(ParseForLoop) {
    auto ast = parse("void main() { for (int i = 0; i < 10; i = i + 1) { return; } }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* forStmt = dynamic_cast<ForStatement*>(func->body->statements[0].get());
    ASSERT_TRUE(forStmt != nullptr);
    ASSERT_TRUE(forStmt->init != nullptr);
    ASSERT_TRUE(forStmt->condition != nullptr);
    ASSERT_TRUE(forStmt->increment != nullptr);
}

TEST(ParseVarDecl) {
    auto ast = parse("void main() { int x = 42; }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    ASSERT_TRUE(varDecl != nullptr);
    ASSERT_EQ(varDecl->type, Type::INT);
    ASSERT_EQ(varDecl->name, "x");
    ASSERT_TRUE(varDecl->initializer != nullptr);
}

// ── Expression Tests ─────────────────────────────────────────────────────────

TEST(ParseBinaryExpr) {
    auto ast = parse("void main() { int x = 2 + 3; }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* binExpr = dynamic_cast<BinaryExpr*>(varDecl->initializer.get());
    ASSERT_TRUE(binExpr != nullptr);
    ASSERT_EQ(binExpr->op, TokenType::PLUS);
}

TEST(ParsePrecedence) {
    // 2 + 3 * 4 should parse as 2 + (3 * 4)
    auto ast = parse("void main() { int x = 2 + 3 * 4; }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* add = dynamic_cast<BinaryExpr*>(varDecl->initializer.get());
    ASSERT_TRUE(add != nullptr);
    ASSERT_EQ(add->op, TokenType::PLUS);
    // RHS should be a multiplication
    auto* mul = dynamic_cast<BinaryExpr*>(add->right.get());
    ASSERT_TRUE(mul != nullptr);
    ASSERT_EQ(mul->op, TokenType::STAR);
}

TEST(ParseFunctionCall) {
    auto ast = parse("void main() { foo(1, 2); }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* exprStmt = dynamic_cast<ExprStatement*>(func->body->statements[0].get());
    auto* call = dynamic_cast<CallExpr*>(exprStmt->expression.get());
    ASSERT_TRUE(call != nullptr);
    ASSERT_EQ(call->callee, "foo");
    ASSERT_EQ(call->arguments.size(), (size_t)2);
}

TEST(ParseUnaryExpr) {
    auto ast = parse("void main() { int x = -5; }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* unary = dynamic_cast<UnaryExpr*>(varDecl->initializer.get());
    ASSERT_TRUE(unary != nullptr);
    ASSERT_EQ(unary->op, TokenType::MINUS);
}

TEST(ParseAssignment) {
    auto ast = parse("void main() { int x; x = 10; }");
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* exprStmt = dynamic_cast<ExprStatement*>(func->body->statements[1].get());
    auto* assign = dynamic_cast<AssignExpr*>(exprStmt->expression.get());
    ASSERT_TRUE(assign != nullptr);
    ASSERT_EQ(assign->name, "x");
}

// ── Error Handling Tests ─────────────────────────────────────────────────────

TEST(ParseErrorMissingSemicolon) {
    ASSERT_THROWS(parse("void main() { int x = 5 }"));
}

TEST(ParseErrorMissingParen) {
    ASSERT_THROWS(parse("void main( { return 0; }"));
}

// ── AST Print Test ───────────────────────────────────────────────────────────

TEST(ASTPrintBasic) {
    std::string output = getAST("int main() { return 0; }");
    ASSERT_TRUE(output.find("FuncDecl") != std::string::npos);
    ASSERT_TRUE(output.find("ReturnStatement") != std::string::npos);
}

RUN_ALL_TESTS()
