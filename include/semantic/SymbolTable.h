#ifndef MINI_C_SYMBOL_TABLE_H
#define MINI_C_SYMBOL_TABLE_H

#include "parser/AST.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <stdexcept>

/**
 * Symbol Table for Mini-C Semantic Analysis
 *
 * Maintains a stack of scopes to handle nested blocks and function
 * boundaries. Each scope maps identifiers to their symbol information
 * (type, whether it's a function, parameter types if applicable).
 *
 * Scope rules:
 *   - Global scope is always at the bottom of the stack.
 *   - Each '{' block pushes a new scope; '}' pops it.
 *   - Name lookup searches from innermost to outermost scope.
 *   - Variables in inner scopes shadow outer declarations.
 */

/// Information stored for each declared symbol
struct SymbolInfo {
    Type type;                                       // return type or variable type
    bool isFunction;                                 // true for function declarations
    std::vector<Type> paramTypes;                    // parameter types (functions only)
};

class SymbolTable {
public:
    SymbolTable();

    /// Push a new (empty) scope onto the stack
    void pushScope();

    /// Pop the innermost scope
    void popScope();

    /// Declare a variable in the current (innermost) scope
    /// Throws if the name is already declared in the same scope.
    void declareVariable(const std::string& name, Type type);

    /// Declare a function in the current scope
    void declareFunction(const std::string& name, Type returnType,
                         const std::vector<Type>& paramTypes);

    /// Look up a symbol by name (searches inner → outer).
    /// Returns nullptr if not found.
    const SymbolInfo* lookup(const std::string& name) const;

    /// Look up only in the current (innermost) scope.
    const SymbolInfo* lookupCurrent(const std::string& name) const;

private:
    /// Each scope is a map from identifier name to its SymbolInfo
    std::vector<std::unordered_map<std::string, SymbolInfo>> scopes;
};

#endif // MINI_C_SYMBOL_TABLE_H
