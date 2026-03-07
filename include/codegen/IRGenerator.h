#ifndef MINI_C_IR_GENERATOR_H
#define MINI_C_IR_GENERATOR_H

#include "parser/AST.h"
#include <string>
#include <sstream>
#include <unordered_map>

/**
 * LLVM IR Code Generator for Mini-C
 *
 * Traverses the AST via the visitor pattern and emits LLVM IR as text.
 * The generated .ll file can be compiled with:
 *     llc output.ll -o output.s          # LLVM IR → x86 assembly
 *     gcc output.s -o output             # assemble and link
 *
 * IR Strategy:
 *   - Uses alloca/load/store (stack-based) rather than SSA phi nodes.
 *     LLVM's mem2reg pass promotes these to registers automatically.
 *   - Virtual registers are named %t0, %t1, ... (monotonically increasing)
 *   - Labels use descriptive names: entry, if.then.0, while.cond.1, etc.
 *
 * Type mapping:
 *   Mini-C int   → LLVM i32
 *   Mini-C float → LLVM double
 *   Mini-C char  → LLVM i8
 *   Mini-C void  → LLVM void
 */
class IRGenerator : public ASTVisitor {
public:
    IRGenerator();

    /// Generate LLVM IR for the entire program
    std::string generate(Program* program);

    // ── ASTVisitor interface ─────────────────────────────────────────────

    void visit(IntLiteral& node) override;
    void visit(FloatLiteral& node) override;
    void visit(CharLiteral& node) override;
    void visit(StringLiteral& node) override;
    void visit(Identifier& node) override;
    void visit(BinaryExpr& node) override;
    void visit(UnaryExpr& node) override;
    void visit(CallExpr& node) override;
    void visit(AssignExpr& node) override;

    void visit(ExprStatement& node) override;
    void visit(VarDecl& node) override;
    void visit(Block& node) override;
    void visit(IfStatement& node) override;
    void visit(WhileStatement& node) override;
    void visit(ForStatement& node) override;
    void visit(ReturnStatement& node) override;

    void visit(FuncDecl& node) override;
    void visit(Program& node) override;

private:
    std::ostringstream output;   // accumulated IR text
    int tempCount;               // counter for virtual registers
    int labelCount;              // counter for labels
    int stringCount;             // counter for string constants

    std::string lastValue;       // the LLVM value of the last expression
    std::string lastLLVMType;    // the LLVM type of the last expression

    /// Map variable names to their alloca register (per-function, %name.addr)
    std::unordered_map<std::string, std::string> namedValues;

    /// Map variable names to their LLVM type string
    std::unordered_map<std::string, std::string> namedTypes;

    /// Accumulated string constants (emitted at module level)
    std::vector<std::pair<std::string, std::string>> stringConstants;

    /// Accumulated extern (declare) statements
    std::vector<std::string> externDeclarations;

    /// Generate a fresh temporary register name
    std::string newTemp();

    /// Generate a fresh label with a descriptive prefix
    std::string newLabel(const std::string& prefix);

    /// Emit a single IR instruction (indented)
    void emit(const std::string& instruction);

    /// Emit a label line
    void emitLabel(const std::string& label);

    /// Convert a Mini-C Type to its LLVM IR type string
    static std::string toLLVMType(Type type);

    /// Get the LLVM type of a variable by name
    std::string getVarType(const std::string& name) const;
};

#endif // MINI_C_IR_GENERATOR_H
