#include "semantic/TypeChecker.h"
#include <iostream>

TypeChecker::TypeChecker() : currentFunctionReturnType(Type::VOID) {}

bool TypeChecker::check(Program* program) {
    program->accept(*this);

    // Print collected errors
    for (const auto& err : errors) {
        std::cerr << err << std::endl;
    }

    return errors.empty();
}

const std::vector<std::string>& TypeChecker::getErrors() const {
    return errors;
}

void TypeChecker::reportError(int line, int col, const std::string& message) {
    errors.push_back(std::to_string(line) + ":" + std::to_string(col) +
                     ": error: " + message);
}

Type TypeChecker::promoteArithmetic(Type left, Type right) {
    // char promotes to int; int promotes to float
    if (left == Type::FLOAT || right == Type::FLOAT) return Type::FLOAT;
    if (left == Type::INT   || right == Type::INT)   return Type::INT;
    return Type::INT; // char op char → int
}

bool TypeChecker::isAssignable(Type to, Type from) const {
    if (to == from) return true;
    // Allow implicit promotions: char→int, int→float, char→float
    if (to == Type::INT   && from == Type::CHAR)  return true;
    if (to == Type::FLOAT && from == Type::INT)   return true;
    if (to == Type::FLOAT && from == Type::CHAR)  return true;
    return false;
}

// ═══════════════════════════════════════════════════════════════════════════════
// Expression Visitors
// ═══════════════════════════════════════════════════════════════════════════════

void TypeChecker::visit(IntLiteral& node) {
    node.resolvedType = Type::INT;
}

void TypeChecker::visit(FloatLiteral& node) {
    node.resolvedType = Type::FLOAT;
}

void TypeChecker::visit(CharLiteral& node) {
    node.resolvedType = Type::CHAR;
}

void TypeChecker::visit(StringLiteral& node) {
    // Strings are stored as char pointers internally; we represent as INT
    // for simplicity (pointer-sized value in our minimal type system).
    node.resolvedType = Type::INT;
}

void TypeChecker::visit(Identifier& node) {
    const SymbolInfo* info = symbols.lookup(node.name);
    if (!info) {
        reportError(node.line, node.column,
                    "undeclared identifier '" + node.name + "'");
        node.resolvedType = Type::INT; // default to avoid cascading errors
        return;
    }
    node.resolvedType = info->type;
}

void TypeChecker::visit(BinaryExpr& node) {
    node.left->accept(*this);
    node.right->accept(*this);

    Type leftType = node.left->resolvedType;
    Type rightType = node.right->resolvedType;

    switch (node.op) {
        // Arithmetic operators: result is promoted type
        case TokenType::PLUS:
        case TokenType::MINUS:
        case TokenType::STAR:
        case TokenType::SLASH:
        case TokenType::PERCENT:
            if (leftType == Type::VOID || rightType == Type::VOID) {
                reportError(node.line, node.column,
                            "cannot apply arithmetic to void type");
            }
            node.resolvedType = promoteArithmetic(leftType, rightType);
            break;

        // Comparison operators: result is int (boolean)
        case TokenType::EQUAL:
        case TokenType::NOT_EQUAL:
        case TokenType::LESS:
        case TokenType::GREATER:
        case TokenType::LESS_EQUAL:
        case TokenType::GREATER_EQUAL:
            node.resolvedType = Type::INT;
            break;

        // Logical operators: operands should be int-like, result is int
        case TokenType::AND:
        case TokenType::OR:
            node.resolvedType = Type::INT;
            break;

        default:
            reportError(node.line, node.column, "unknown binary operator");
            node.resolvedType = Type::INT;
            break;
    }
}

void TypeChecker::visit(UnaryExpr& node) {
    node.operand->accept(*this);
    Type opType = node.operand->resolvedType;

    switch (node.op) {
        case TokenType::MINUS:
            if (opType == Type::VOID) {
                reportError(node.line, node.column,
                            "cannot negate void expression");
            }
            node.resolvedType = opType;
            break;

        case TokenType::NOT:
            node.resolvedType = Type::INT; // logical not returns int
            break;

        default:
            reportError(node.line, node.column, "unknown unary operator");
            node.resolvedType = Type::INT;
            break;
    }
}

void TypeChecker::visit(CallExpr& node) {
    const SymbolInfo* info = symbols.lookup(node.callee);
    if (!info) {
        reportError(node.line, node.column,
                    "undeclared function '" + node.callee + "'");
        node.resolvedType = Type::INT;
        return;
    }

    if (!info->isFunction) {
        reportError(node.line, node.column,
                    "'" + node.callee + "' is not a function");
        node.resolvedType = Type::INT;
        return;
    }

    // Check argument count
    if (node.arguments.size() != info->paramTypes.size()) {
        reportError(node.line, node.column,
                    "function '" + node.callee + "' expects " +
                    std::to_string(info->paramTypes.size()) +
                    " arguments, got " +
                    std::to_string(node.arguments.size()));
    }

    // Type-check each argument
    for (size_t i = 0; i < node.arguments.size(); i++) {
        node.arguments[i]->accept(*this);
        if (i < info->paramTypes.size()) {
            Type expected = info->paramTypes[i];
            Type actual = node.arguments[i]->resolvedType;
            if (!isAssignable(expected, actual)) {
                reportError(node.arguments[i]->line, node.arguments[i]->column,
                            "argument type mismatch: expected " +
                            typeToString(expected) + ", got " +
                            typeToString(actual));
            }
        }
    }

    node.resolvedType = info->type; // function's return type
}

void TypeChecker::visit(AssignExpr& node) {
    node.value->accept(*this);

    const SymbolInfo* info = symbols.lookup(node.name);
    if (!info) {
        reportError(node.line, node.column,
                    "undeclared variable '" + node.name + "'");
        node.resolvedType = Type::INT;
        return;
    }

    if (info->isFunction) {
        reportError(node.line, node.column,
                    "cannot assign to function '" + node.name + "'");
    }

    if (!isAssignable(info->type, node.value->resolvedType)) {
        reportError(node.line, node.column,
                    "type mismatch in assignment: cannot assign " +
                    typeToString(node.value->resolvedType) + " to " +
                    typeToString(info->type));
    }

    node.resolvedType = info->type;
}

// ═══════════════════════════════════════════════════════════════════════════════
// Statement Visitors
// ═══════════════════════════════════════════════════════════════════════════════

void TypeChecker::visit(ExprStatement& node) {
    node.expression->accept(*this);
}

void TypeChecker::visit(VarDecl& node) {
    // Register the variable in the current scope
    try {
        symbols.declareVariable(node.name, node.type);
    } catch (const std::runtime_error& e) {
        reportError(node.line, node.column, e.what());
    }

    // Type-check the initializer if present
    if (node.initializer) {
        node.initializer->accept(*this);
        if (!isAssignable(node.type, node.initializer->resolvedType)) {
            reportError(node.line, node.column,
                        "cannot initialize " + typeToString(node.type) +
                        " variable with " +
                        typeToString(node.initializer->resolvedType));
        }
    }
}

void TypeChecker::visit(Block& node) {
    symbols.pushScope();
    for (auto& stmt : node.statements) {
        stmt->accept(*this);
    }
    symbols.popScope();
}

void TypeChecker::visit(IfStatement& node) {
    node.condition->accept(*this);
    node.thenBranch->accept(*this);
    if (node.elseBranch) {
        node.elseBranch->accept(*this);
    }
}

void TypeChecker::visit(WhileStatement& node) {
    node.condition->accept(*this);
    node.body->accept(*this);
}

void TypeChecker::visit(ForStatement& node) {
    symbols.pushScope(); // for-init variables scoped to the for loop
    if (node.init)      node.init->accept(*this);
    if (node.condition) node.condition->accept(*this);
    if (node.increment) node.increment->accept(*this);
    node.body->accept(*this);
    symbols.popScope();
}

void TypeChecker::visit(ReturnStatement& node) {
    if (node.value) {
        node.value->accept(*this);
        if (!isAssignable(currentFunctionReturnType, node.value->resolvedType)) {
            reportError(node.line, node.column,
                        "return type mismatch: expected " +
                        typeToString(currentFunctionReturnType) + ", got " +
                        typeToString(node.value->resolvedType));
        }
    } else if (currentFunctionReturnType != Type::VOID) {
        reportError(node.line, node.column,
                    "non-void function must return a value");
    }
}

// ═══════════════════════════════════════════════════════════════════════════════
// Top-Level Visitors
// ═══════════════════════════════════════════════════════════════════════════════

void TypeChecker::visit(FuncDecl& node) {
    // Function is already pre-registered in visit(Program&).
    // Extern declarations (no body) — nothing more to do.
    if (!node.body) {
        return;
    }

    // Enter function body scope and declare parameters
    Type prevReturnType = currentFunctionReturnType;
    currentFunctionReturnType = node.returnType;

    symbols.pushScope();
    for (const auto& param : node.parameters) {
        try {
            symbols.declareVariable(param.second, param.first);
        } catch (const std::runtime_error& e) {
            reportError(node.line, node.column, e.what());
        }
    }

    // Type-check the body (Block will push its own scope)
    for (auto& stmt : node.body->statements) {
        stmt->accept(*this);
    }

    symbols.popScope();
    currentFunctionReturnType = prevReturnType;
}

void TypeChecker::visit(Program& node) {
    // First pass: pre-register all function declarations (including externs)
    // so that functions can call each other regardless of declaration order.
    for (auto& decl : node.declarations) {
        auto* func = dynamic_cast<FuncDecl*>(decl.get());
        if (func) {
            std::vector<Type> paramTypes;
            for (const auto& param : func->parameters) {
                paramTypes.push_back(param.first);
            }
            try {
                symbols.declareFunction(func->name, func->returnType, paramTypes);
            } catch (const std::runtime_error&) {
                // Will be reported during the main pass
            }
        }
    }

    for (auto& decl : node.declarations) {
        decl->accept(*this);
    }
}
