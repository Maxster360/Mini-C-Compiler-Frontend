#include "semantic/SymbolTable.h"

SymbolTable::SymbolTable() {
    // Start with the global scope
    pushScope();
}

void SymbolTable::pushScope() {
    scopes.emplace_back();
}

void SymbolTable::popScope() {
    if (scopes.size() <= 1) {
        throw std::runtime_error("cannot pop global scope");
    }
    scopes.pop_back();
}

void SymbolTable::declareVariable(const std::string& name, Type type) {
    auto& current = scopes.back();
    if (current.find(name) != current.end()) {
        throw std::runtime_error("redeclaration of '" + name + "'");
    }
    current[name] = SymbolInfo{type, false, {}};
}

void SymbolTable::declareFunction(const std::string& name, Type returnType,
                                   const std::vector<Type>& paramTypes) {
    auto& current = scopes.back();
    if (current.find(name) != current.end()) {
        throw std::runtime_error("redeclaration of function '" + name + "'");
    }
    current[name] = SymbolInfo{returnType, true, paramTypes};
}

const SymbolInfo* SymbolTable::lookup(const std::string& name) const {
    // Search from innermost scope outward
    for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) {
            return &found->second;
        }
    }
    return nullptr;
}

const SymbolInfo* SymbolTable::lookupCurrent(const std::string& name) const {
    auto found = scopes.back().find(name);
    if (found != scopes.back().end()) {
        return &found->second;
    }
    return nullptr;
}
