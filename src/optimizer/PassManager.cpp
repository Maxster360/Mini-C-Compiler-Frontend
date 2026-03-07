#include "optimizer/PassManager.h"
#include <chrono>
#include <regex>
#include <unordered_map>
#include <unordered_set>
#include <sstream>
#include <algorithm>
#include <iomanip>

PassManager::PassManager()
    : enableConstantFolding(false), enableDCE(false) {}

void PassManager::addDefaultPasses() {
    enableConstantFolding = true;
    enableDCE = true;
}

void PassManager::run(Program* program) {
    stats.clear();

    // Pass 1: Constant Folding
    if (enableConstantFolding) {
        auto start = std::chrono::high_resolution_clock::now();
        ConstantFolder folder;
        int folds = folder.fold(program);
        auto end = std::chrono::high_resolution_clock::now();

        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        stats.push_back({"Constant Folding", folds, ms});
    }

    // Pass 2: Dead Code Elimination
    if (enableDCE) {
        auto start = std::chrono::high_resolution_clock::now();
        DeadCodeEliminator dce;
        int elims = dce.eliminate(program);
        auto end = std::chrono::high_resolution_clock::now();

        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        stats.push_back({"Dead Code Elimination", elims, ms});
    }
}

// ─── Register Allocation Analysis ──────────────────────────────────────────

/**
 * Basic register allocation analysis.
 *
 * This method demonstrates the key concepts of register allocation:
 *
 * 1. Parse the IR to identify virtual register definitions and uses
 * 2. Build live ranges for each virtual register
 * 3. Construct an interference graph (registers live at the same time)
 * 4. Apply greedy graph coloring to assign physical registers
 * 5. Report spills if we exceed the physical register limit
 *
 * This is a simplified version of the algorithms used in production
 * compilers (e.g., LLVM uses a combination of live-range splitting
 * and greedy graph coloring with priority queues).
 */
RegisterStats PassManager::analyzeRegisters(const std::string& ir,
                                             int physicalRegLimit) {
    RegisterStats result = {0, 0, 0, 0};

    // Step 1: Parse IR to find virtual register defs and uses
    // Virtual registers match the pattern: %t[0-9]+
    std::unordered_map<std::string, int> regFirstDef;  // reg → first line
    std::unordered_map<std::string, int> regLastUse;   // reg → last line

    std::istringstream stream(ir);
    std::string line;
    int lineNum = 0;

    while (std::getline(stream, line)) {
        lineNum++;

        // Find all virtual register references (%t followed by digits)
        size_t pos = 0;
        while ((pos = line.find("%t", pos)) != std::string::npos) {
            size_t start = pos;
            pos += 2; // skip "%t"
            while (pos < line.size() && std::isdigit(line[pos])) {
                pos++;
            }

            if (pos > start + 2) { // at least one digit after %t
                std::string reg = line.substr(start, pos - start);

                // Track first definition and last use
                if (regFirstDef.find(reg) == regFirstDef.end()) {
                    regFirstDef[reg] = lineNum;
                }
                regLastUse[reg] = lineNum;
            }
        }
    }

    result.totalVirtualRegs = static_cast<int>(regFirstDef.size());

    // Step 2: Compute live ranges and find max simultaneously live
    // A register is live from its definition to its last use
    struct LiveRange {
        int start;
        int end;
        std::string name;
    };

    std::vector<LiveRange> ranges;
    for (const auto& def : regFirstDef) {
        auto useIt = regLastUse.find(def.first);
        if (useIt != regLastUse.end()) {
            ranges.push_back({def.second, useIt->second, def.first});
        }
    }

    // Find maximum number of overlapping live ranges (register pressure)
    int maxLine = lineNum;
    int maxLive = 0;
    for (int l = 1; l <= maxLine; l++) {
        int liveCount = 0;
        for (const auto& r : ranges) {
            if (r.start <= l && l <= r.end) {
                liveCount++;
            }
        }
        maxLive = std::max(maxLive, liveCount);
    }
    result.maxLiveAtAnyPoint = maxLive;

    // Step 3: Greedy graph coloring for register assignment
    // Sort ranges by start point (linear scan approach)
    std::sort(ranges.begin(), ranges.end(),
              [](const LiveRange& a, const LiveRange& b) {
                  return a.start < b.start;
              });

    // Assign colors (physical registers) greedily
    // color[reg] = assigned physical register number
    std::unordered_map<std::string, int> color;
    int colorsUsed = 0;

    for (const auto& range : ranges) {
        // Find which colors are used by overlapping live ranges
        std::unordered_set<int> usedColors;
        for (const auto& other : ranges) {
            if (other.name == range.name) continue;
            if (other.start <= range.end && other.end >= range.start) {
                // Overlapping range
                auto it = color.find(other.name);
                if (it != color.end()) {
                    usedColors.insert(it->second);
                }
            }
        }

        // Assign the lowest available color
        int assignedColor = 0;
        while (usedColors.count(assignedColor)) {
            assignedColor++;
        }
        color[range.name] = assignedColor;
        colorsUsed = std::max(colorsUsed, assignedColor + 1);
    }

    result.physicalRegsNeeded = colorsUsed;

    // Step 4: Estimate spills
    if (colorsUsed > physicalRegLimit) {
        result.spillsEstimated = colorsUsed - physicalRegLimit;
    }

    return result;
}

// ─── Statistics Reporting ─────────────────────────────────────────────────────

void PassManager::printStats(std::ostream& os) const {
    os << "\n=== Optimization Statistics ===\n";
    os << std::left << std::setw(25) << "Pass"
       << std::setw(15) << "Items"
       << std::setw(15) << "Time (ms)" << "\n";
    os << std::string(55, '-') << "\n";

    for (const auto& s : stats) {
        os << std::left << std::setw(25) << s.name
           << std::setw(15) << s.itemsProcessed
           << std::fixed << std::setprecision(3) << s.compileTimeMs << "\n";
    }
}

const std::vector<PassStats>& PassManager::getStats() const {
    return stats;
}
