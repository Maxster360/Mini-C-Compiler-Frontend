#include "test_main.h"
#include "lexer/Lexer.h"
#include "parser/Parser.h"
#include "semantic/TypeChecker.h"
#include "codegen/IRGenerator.h"
#include <sstream>

// ── Helper: compile source to LLVM IR ────────────────────────────────────────

static std::string compile(const std::string& src) {
    Lexer lexer(src, "test.mc");
    auto tokens = lexer.tokenize();

    Parser parser(tokens, "test.mc");
    auto ast = parser.parse();

    TypeChecker checker;
    checker.check(ast.get());

    IRGenerator codegen;
    return codegen.generate(ast.get());
}

// ── Basic IR Generation Tests ────────────────────────────────────────────────

TEST(CodegenEmptyMain) {
    std::string ir = compile("int main() { return 0; }");
    ASSERT_TRUE(ir.find("define i32 @main()") != std::string::npos);
    ASSERT_TRUE(ir.find("ret i32 0") != std::string::npos);
}

TEST(CodegenVoidFunction) {
    std::string ir = compile("void foo() { return; }");
    ASSERT_TRUE(ir.find("define void @foo()") != std::string::npos);
    ASSERT_TRUE(ir.find("ret void") != std::string::npos);
}

TEST(CodegenFunctionParams) {
    std::string ir = compile("int add(int a, int b) { return a; }");
    ASSERT_TRUE(ir.find("define i32 @add(i32 %a.param, i32 %b.param)") !=
                std::string::npos);
    ASSERT_TRUE(ir.find("alloca i32") != std::string::npos);
}

// ── Variable Tests ───────────────────────────────────────────────────────────

TEST(CodegenLocalVariable) {
    std::string ir = compile("int main() { int x = 42; return x; }");
    ASSERT_TRUE(ir.find("alloca i32") != std::string::npos);
    ASSERT_TRUE(ir.find("store i32 42") != std::string::npos);
    ASSERT_TRUE(ir.find("load i32") != std::string::npos);
}

TEST(CodegenFloatVariable) {
    std::string ir = compile("int main() { float x = 3.14; return 0; }");
    ASSERT_TRUE(ir.find("alloca double") != std::string::npos);
}

// ── Arithmetic Tests ─────────────────────────────────────────────────────────

TEST(CodegenAddition) {
    std::string ir = compile("int main() { int x = 2 + 3; return x; }");
    ASSERT_TRUE(ir.find("add i32") != std::string::npos);
}

TEST(CodegenSubtraction) {
    std::string ir = compile("int main() { int x = 10 - 4; return x; }");
    ASSERT_TRUE(ir.find("sub i32") != std::string::npos);
}

TEST(CodegenMultiplication) {
    std::string ir = compile("int main() { int x = 3 * 7; return x; }");
    ASSERT_TRUE(ir.find("mul i32") != std::string::npos);
}

TEST(CodegenDivision) {
    std::string ir = compile("int main() { int x = 10 / 3; return x; }");
    ASSERT_TRUE(ir.find("sdiv i32") != std::string::npos);
}

// ── Comparison Tests ─────────────────────────────────────────────────────────

TEST(CodegenComparison) {
    std::string ir = compile("int main() { int x = 5 > 3; return x; }");
    ASSERT_TRUE(ir.find("icmp sgt") != std::string::npos);
    ASSERT_TRUE(ir.find("zext i1") != std::string::npos);
}

// ── Control Flow Tests ───────────────────────────────────────────────────────

TEST(CodegenIfStatement) {
    std::string ir = compile(
        "int main() {"
        "  int x = 5;"
        "  if (x > 0) { x = 1; }"
        "  return x;"
        "}");
    ASSERT_TRUE(ir.find("br i1") != std::string::npos);
    ASSERT_TRUE(ir.find("if.then") != std::string::npos);
    ASSERT_TRUE(ir.find("if.end") != std::string::npos);
}

TEST(CodegenWhileLoop) {
    std::string ir = compile(
        "int main() {"
        "  int i = 0;"
        "  while (i < 10) { i = i + 1; }"
        "  return i;"
        "}");
    ASSERT_TRUE(ir.find("while.cond") != std::string::npos);
    ASSERT_TRUE(ir.find("while.body") != std::string::npos);
    ASSERT_TRUE(ir.find("while.end") != std::string::npos);
}

TEST(CodegenForLoop) {
    std::string ir = compile(
        "int main() {"
        "  int sum = 0;"
        "  for (int i = 0; i < 5; i = i + 1) { sum = sum + i; }"
        "  return sum;"
        "}");
    ASSERT_TRUE(ir.find("for.cond") != std::string::npos);
    ASSERT_TRUE(ir.find("for.body") != std::string::npos);
    ASSERT_TRUE(ir.find("for.incr") != std::string::npos);
}

// ── Function Call Tests ──────────────────────────────────────────────────────

TEST(CodegenFunctionCall) {
    std::string ir = compile(
        "int square(int x) { return x * x; }"
        "int main() { int y = square(5); return y; }");
    ASSERT_TRUE(ir.find("call i32 @square(i32") != std::string::npos);
}

// ── Module Structure Tests ───────────────────────────────────────────────────

TEST(CodegenModuleHeader) {
    std::string ir = compile("int main() { return 0; }");
    ASSERT_TRUE(ir.find("ModuleID") != std::string::npos);
    ASSERT_TRUE(ir.find("target triple") != std::string::npos);
}

TEST(CodegenExternDeclaration) {
    std::string ir = compile(
        "extern void printf(int value);"
        "int main() { printf(42); return 0; }");
    ASSERT_TRUE(ir.find("declare void @printf(i32)") != std::string::npos);
    ASSERT_TRUE(ir.find("call void @printf(i32") != std::string::npos);
}

// ── Unary Operator Tests ─────────────────────────────────────────────────────

TEST(CodegenNegation) {
    std::string ir = compile("int main() { int x = -5; return x; }");
    ASSERT_TRUE(ir.find("sub i32 0,") != std::string::npos);
}

TEST(CodegenLogicalNot) {
    std::string ir = compile("int main() { int x = !0; return x; }");
    ASSERT_TRUE(ir.find("icmp eq") != std::string::npos);
}

RUN_ALL_TESTS()
