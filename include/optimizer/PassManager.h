#ifndef MINI_C_PASS_MANAGER_H
#define MINI_C_PASS_MANAGER_H

#include "parser/AST.h"
#include "optimizer/ConstantFolder.h"
#include "optimizer/DeadCodeEliminator.h"
#include <string>
#include <vector>
#include <iostream>

/**
 * Optimization Pass Manager
 *
 * Orchestrates the optimization pipeline and reports statistics on the
 * impact of each pass. Also includes a basic register allocation analysis
 * that estimates the number of physical registers needed for the
 * generated LLVM IR.
 *
 * Pipeline order:
 *   1. Constant Folding   (AST → AST, reduces expressions)
 *   2. Dead Code Elim.    (AST → AST, removes unreachable code)
 *   3. Register Analysis   (IR → stats, estimates register pressure)
 *
 * Each pass reports:
 *   - Items processed (folds, eliminations, registers)
 *   - Compile-time cost of the pass itself
 */

/// Statistics for a single optimization pass
struct PassStats {
    std::string name;
    int itemsProcessed;       // e.g., folds performed, statements eliminated
    double compileTimeMs;     // wall-clock time for this pass
};

/// Register allocation analysis results
struct RegisterStats {
    int totalVirtualRegs;     // total unique virtual registers in the IR
    int maxLiveAtAnyPoint;    // peak number of simultaneously live registers
    int physicalRegsNeeded;   // minimum physical registers needed (graph coloring)
    int spillsEstimated;      // estimated spills if limited to N physical registers
};

class PassManager {
public:
    PassManager();

    /// Enable the default optimization pipeline
    void addDefaultPasses();

    /// Run all enabled passes on the AST
    void run(Program* program);

    /// Perform basic register allocation analysis on generated IR.
    /// This demonstrates the concept of mapping virtual registers
    /// to a limited set of physical registers using greedy coloring.
    RegisterStats analyzeRegisters(const std::string& ir, int physicalRegLimit = 16);

    /// Print pass statistics to a stream
    void printStats(std::ostream& os) const;

    /// Get collected statistics
    const std::vector<PassStats>& getStats() const;

private:
    bool enableConstantFolding;
    bool enableDCE;
    std::vector<PassStats> stats;
};

#endif // MINI_C_PASS_MANAGER_H
