#include "test_main.h"
#include "lexer/Lexer.h"
#include "parser/Parser.h"
#include "semantic/TypeChecker.h"
#include "codegen/IRGenerator.h"
#include "optimizer/ConstantFolder.h"
#include "optimizer/DeadCodeEliminator.h"
#include "optimizer/PassManager.h"
#include <sstream>

// ── Helpers ──────────────────────────────────────────────────────────────────

static std::unique_ptr<Program> parseAndCheck(const std::string& src) {
    Lexer lexer(src, "test.mc");
    auto tokens = lexer.tokenize();
    Parser parser(tokens, "test.mc");
    auto ast = parser.parse();
    TypeChecker checker;
    checker.check(ast.get());
    return ast;
}

static std::string compileWithOpt(const std::string& src) {
    auto ast = parseAndCheck(src);
    PassManager pm;
    pm.addDefaultPasses();
    pm.run(ast.get());
    IRGenerator codegen;
    return codegen.generate(ast.get());
}

// ── Constant Folding Tests ───────────────────────────────────────────────────

TEST(FoldIntegerArithmetic) {
    auto ast = parseAndCheck("int main() { int x = 2 + 3; return x; }");
    ConstantFolder folder;
    int folds = folder.fold(ast.get());
    ASSERT_TRUE(folds > 0);

    // After folding, the initializer should be IntLiteral(5)
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* lit = dynamic_cast<IntLiteral*>(varDecl->initializer.get());
    ASSERT_TRUE(lit != nullptr);
    ASSERT_EQ(lit->value, 5);
}

TEST(FoldMultiplication) {
    auto ast = parseAndCheck("int main() { int x = 4 * 5; return x; }");
    ConstantFolder folder;
    folder.fold(ast.get());

    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* lit = dynamic_cast<IntLiteral*>(varDecl->initializer.get());
    ASSERT_TRUE(lit != nullptr);
    ASSERT_EQ(lit->value, 20);
}

TEST(FoldComparison) {
    auto ast = parseAndCheck("int main() { int x = 10 > 5; return x; }");
    ConstantFolder folder;
    folder.fold(ast.get());

    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* lit = dynamic_cast<IntLiteral*>(varDecl->initializer.get());
    ASSERT_TRUE(lit != nullptr);
    ASSERT_EQ(lit->value, 1); // 10 > 5 is true
}

TEST(FoldUnaryNegation) {
    auto ast = parseAndCheck("int main() { int x = -(-7); return x; }");
    ConstantFolder folder;
    int folds = folder.fold(ast.get());
    ASSERT_TRUE(folds >= 2); // fold inner -7, then negate to 7

    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* lit = dynamic_cast<IntLiteral*>(varDecl->initializer.get());
    ASSERT_TRUE(lit != nullptr);
    ASSERT_EQ(lit->value, 7);
}

TEST(FoldFloatArithmetic) {
    auto ast = parseAndCheck("int main() { float x = 1.5 + 2.5; return 0; }");
    ConstantFolder folder;
    int folds = folder.fold(ast.get());
    ASSERT_TRUE(folds > 0);

    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    auto* varDecl = dynamic_cast<VarDecl*>(func->body->statements[0].get());
    auto* lit = dynamic_cast<FloatLiteral*>(varDecl->initializer.get());
    ASSERT_TRUE(lit != nullptr);
    // 1.5 + 2.5 = 4.0
    ASSERT_TRUE(lit->value > 3.99 && lit->value < 4.01);
}

TEST(FoldNoChange) {
    // Variables can't be folded at compile time
    auto ast = parseAndCheck("int main() { int a = 1; int b = a + 2; return b; }");
    ConstantFolder folder;
    int folds = folder.fold(ast.get());
    // a + 2 can't be folded because a is a variable
    // Only the literal 1 and literal 2 are constants, but they're not in the same expr
    ASSERT_EQ(folds, 0);
}

// ── Dead Code Elimination Tests ──────────────────────────────────────────────

TEST(DCEUnreachableAfterReturn) {
    auto ast = parseAndCheck(
        "int main() { return 0; int x = 5; int y = 10; }");
    DeadCodeEliminator dce;
    int elims = dce.eliminate(ast.get());
    ASSERT_TRUE(elims > 0);

    // After DCE, the function should only have the return statement
    auto* func = dynamic_cast<FuncDecl*>(ast->declarations[0].get());
    ASSERT_EQ(func->body->statements.size(), (size_t)1);
    ASSERT_TRUE(dynamic_cast<ReturnStatement*>(
        func->body->statements[0].get()) != nullptr);
}

TEST(DCEConstantIfTrue) {
    auto ast = parseAndCheck(
        "int main() { if (1) { return 1; } else { return 0; } }");
    DeadCodeEliminator dce;
    int elims = dce.eliminate(ast.get());
    ASSERT_TRUE(elims > 0);
    // The if should be replaced with the then-branch
}

TEST(DCEConstantIfFalse) {
    auto ast = parseAndCheck(
        "int main() { if (0) { return 1; } else { return 0; } }");
    DeadCodeEliminator dce;
    int elims = dce.eliminate(ast.get());
    ASSERT_TRUE(elims > 0);
    // The if should be replaced with the else-branch
}

TEST(DCEDeadWhile) {
    auto ast = parseAndCheck(
        "int main() { while (0) { int x = 5; } return 0; }");
    DeadCodeEliminator dce;
    int elims = dce.eliminate(ast.get());
    ASSERT_TRUE(elims > 0);
    // while(0) should be removed
}

// ── Pass Manager Tests ───────────────────────────────────────────────────────

TEST(PassManagerStats) {
    auto ast = parseAndCheck(
        "int main() { int x = 2 + 3; return 0; int dead = 5; }");
    PassManager pm;
    pm.addDefaultPasses();
    pm.run(ast.get());

    auto stats = pm.getStats();
    ASSERT_EQ(stats.size(), (size_t)2); // CF + DCE
    ASSERT_TRUE(stats[0].name == "Constant Folding");
    ASSERT_TRUE(stats[1].name == "Dead Code Elimination");
}

// ── Register Analysis Tests ──────────────────────────────────────────────────

TEST(RegisterAnalysisBasic) {
    std::string ir = compileWithOpt("int main() { int x = 5; return x; }");
    PassManager pm;
    RegisterStats stats = pm.analyzeRegisters(ir);

    ASSERT_TRUE(stats.totalVirtualRegs >= 0);
    ASSERT_TRUE(stats.maxLiveAtAnyPoint >= 0);
    ASSERT_TRUE(stats.physicalRegsNeeded >= 0);
}

TEST(RegisterAnalysisComplex) {
    std::string ir = compileWithOpt(
        "int main() {"
        "  int a = 1; int b = 2; int c = 3;"
        "  int d = a + b; int e = c + d;"
        "  return e;"
        "}");
    PassManager pm;
    RegisterStats stats = pm.analyzeRegisters(ir);

    // Should need at least a few registers for the temps
    ASSERT_TRUE(stats.totalVirtualRegs > 0);
    ASSERT_TRUE(stats.physicalRegsNeeded > 0);
}

// ── Optimization Impact Test ─────────────────────────────────────────────────

TEST(OptimizationReducesIR) {
    std::string src =
        "int main() {"
        "  int x = 2 + 3 * 4;"
        "  if (0) { int dead = 99; }"
        "  return x;"
        "}";

    // Compile without optimization
    auto ast1 = parseAndCheck(src);
    IRGenerator codegen1;
    std::string irNoOpt = codegen1.generate(ast1.get());

    // Compile with optimization
    auto ast2 = parseAndCheck(src);
    PassManager pm;
    pm.addDefaultPasses();
    pm.run(ast2.get());
    IRGenerator codegen2;
    std::string irWithOpt = codegen2.generate(ast2.get());

    // Optimized IR should be shorter (fewer instructions)
    ASSERT_TRUE(irWithOpt.size() <= irNoOpt.size());
}

RUN_ALL_TESTS()
