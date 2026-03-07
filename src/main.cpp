/**
 * Mini-C Compiler Frontend — Driver
 *
 * Orchestrates the full compilation pipeline:
 *   1. Lexical Analysis   (source → tokens)
 *   2. Parsing            (tokens → AST)
 *   3. Semantic Analysis  (type checking + symbol resolution)
 *   4. Optimization       (constant folding, DCE on the AST)
 *   5. Code Generation    (AST → LLVM IR)
 *   6. Register Analysis  (IR → allocation statistics)
 *
 * The generated .ll file can be compiled to native code with:
 *     llc output.ll -o output.s
 *     gcc output.s -o output
 *
 * Usage: mini-c <source.mc> [options]
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>

#include "lexer/Lexer.h"
#include "parser/Parser.h"
#include "semantic/TypeChecker.h"
#include "codegen/IRGenerator.h"
#include "optimizer/PassManager.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Mini-C Compiler v1.0\n"
                  << "Usage: mini-c <source-file> [options]\n\n"
                  << "Options:\n"
                  << "  --emit-tokens    Print lexer token stream\n"
                  << "  --emit-ast       Print abstract syntax tree\n"
                  << "  --emit-ir        Print LLVM IR (default)\n"
                  << "  -O0              Disable optimizations\n"
                  << "  -O1              Enable optimizations (default)\n"
                  << "  --stats          Print optimization statistics\n"
                  << "  -o <file>        Output to file (default: stdout)\n";
        return 1;
    }

    // ── Parse command-line arguments ─────────────────────────────────────

    std::string filename = argv[1];
    bool emitTokens = false;
    bool emitAST = false;
    bool optimize = true;
    bool showStats = false;
    std::string outputFile;

    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--emit-tokens")    emitTokens = true;
        else if (arg == "--emit-ast")  emitAST = true;
        else if (arg == "-O0")         optimize = false;
        else if (arg == "-O1")         optimize = true;
        else if (arg == "--stats")     showStats = true;
        else if (arg == "-o" && i + 1 < argc) outputFile = argv[++i];
        else {
            std::cerr << "error: unknown option '" << arg << "'\n";
            return 1;
        }
    }

    // ── Read source file ─────────────────────────────────────────────────

    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "error: cannot open file '" << filename << "'\n";
        return 1;
    }
    std::stringstream buf;
    buf << file.rdbuf();
    std::string source = buf.str();

    auto totalStart = std::chrono::high_resolution_clock::now();

    // ── Phase 1: Lexical Analysis ────────────────────────────────────────

    auto phaseStart = std::chrono::high_resolution_clock::now();

    Lexer lexer(source, filename);
    std::vector<Token> tokens = lexer.tokenize();

    auto lexTime = std::chrono::duration<double, std::milli>(
        std::chrono::high_resolution_clock::now() - phaseStart).count();

    if (emitTokens) {
        for (const auto& tok : tokens) {
            std::cout << tok.toString() << "\n";
        }
        return 0;
    }

    // ── Phase 2: Parsing ─────────────────────────────────────────────────

    phaseStart = std::chrono::high_resolution_clock::now();

    Parser parser(tokens, filename);
    std::unique_ptr<Program> ast;
    try {
        ast = parser.parse();
    } catch (const std::runtime_error& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }

    auto parseTime = std::chrono::duration<double, std::milli>(
        std::chrono::high_resolution_clock::now() - phaseStart).count();

    if (emitAST) {
        ast->print(std::cout);
        return 0;
    }

    // ── Phase 3: Semantic Analysis ───────────────────────────────────────

    phaseStart = std::chrono::high_resolution_clock::now();

    TypeChecker checker;
    if (!checker.check(ast.get())) {
        return 1; // errors already printed by TypeChecker
    }

    auto semaTime = std::chrono::duration<double, std::milli>(
        std::chrono::high_resolution_clock::now() - phaseStart).count();

    // ── Phase 4: Optimization ────────────────────────────────────────────

    PassManager pm;
    double optTime = 0;

    if (optimize) {
        phaseStart = std::chrono::high_resolution_clock::now();
        pm.addDefaultPasses();
        pm.run(ast.get());
        optTime = std::chrono::duration<double, std::milli>(
            std::chrono::high_resolution_clock::now() - phaseStart).count();
    }

    // ── Phase 5: Code Generation ─────────────────────────────────────────

    phaseStart = std::chrono::high_resolution_clock::now();

    IRGenerator codegen;
    std::string ir = codegen.generate(ast.get());

    auto codegenTime = std::chrono::duration<double, std::milli>(
        std::chrono::high_resolution_clock::now() - phaseStart).count();

    // ── Phase 6: Register Analysis ───────────────────────────────────────

    RegisterStats regStats = pm.analyzeRegisters(ir);

    auto totalTime = std::chrono::duration<double, std::milli>(
        std::chrono::high_resolution_clock::now() - totalStart).count();

    // ── Output ───────────────────────────────────────────────────────────

    if (!outputFile.empty()) {
        std::ofstream out(outputFile);
        if (!out.is_open()) {
            std::cerr << "error: cannot open output file '" << outputFile << "'\n";
            return 1;
        }
        out << ir;
        std::cerr << "Wrote " << ir.size() << " bytes to " << outputFile << "\n";
    } else {
        std::cout << ir;
    }

    // ── Statistics ───────────────────────────────────────────────────────

    if (showStats) {
        std::cerr << "\n=== Compilation Statistics ===\n";
        std::cerr << "Lexing:         " << lexTime << " ms\n";
        std::cerr << "Parsing:        " << parseTime << " ms\n";
        std::cerr << "Semantic:       " << semaTime << " ms\n";
        std::cerr << "Optimization:   " << optTime << " ms\n";
        std::cerr << "Code Gen:       " << codegenTime << " ms\n";
        std::cerr << "Total:          " << totalTime << " ms\n";

        if (optimize) {
            pm.printStats(std::cerr);
        }

        std::cerr << "\n=== Register Allocation Analysis ===\n";
        std::cerr << "Virtual registers:   " << regStats.totalVirtualRegs << "\n";
        std::cerr << "Max live at once:    " << regStats.maxLiveAtAnyPoint << "\n";
        std::cerr << "Physical regs needed:" << regStats.physicalRegsNeeded << "\n";
        std::cerr << "Estimated spills:    " << regStats.spillsEstimated << "\n";
    }

    return 0;
}
