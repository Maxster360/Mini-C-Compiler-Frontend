#include "parser/AST.h"
#include <iomanip>

// ─── Type Helpers ─────────────────────────────────────────────────────────────

std::string typeToString(Type t) {
    switch (t) {
        case Type::INT:   return "int";
        case Type::FLOAT: return "float";
        case Type::CHAR:  return "char";
        case Type::VOID:  return "void";
        default:          return "unknown";
    }
}

Type tokenTypeToType(TokenType tt) {
    switch (tt) {
        case TokenType::INT:   return Type::INT;
        case TokenType::FLOAT: return Type::FLOAT;
        case TokenType::CHAR:  return Type::CHAR;
        case TokenType::VOID:  return Type::VOID;
        default:               return Type::INT;
    }
}

// ─── Helper: print indentation ────────────────────────────────────────────────

static void printIndent(std::ostream& os, int indent) {
    for (int i = 0; i < indent; i++) os << "  ";
}

// ─── Expression Node Implementations ─────────────────────────────────────────

IntLiteral::IntLiteral(int value, int line, int col) : value(value) {
    this->line = line; this->column = col;
    resolvedType = Type::INT;
}
void IntLiteral::accept(ASTVisitor& v) { v.visit(*this); }
void IntLiteral::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "IntLiteral(" << value << ")\n";
}

FloatLiteral::FloatLiteral(double value, int line, int col) : value(value) {
    this->line = line; this->column = col;
    resolvedType = Type::FLOAT;
}
void FloatLiteral::accept(ASTVisitor& v) { v.visit(*this); }
void FloatLiteral::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "FloatLiteral(" << value << ")\n";
}

CharLiteral::CharLiteral(char value, int line, int col) : value(value) {
    this->line = line; this->column = col;
    resolvedType = Type::CHAR;
}
void CharLiteral::accept(ASTVisitor& v) { v.visit(*this); }
void CharLiteral::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "CharLiteral('" << value << "')\n";
}

StringLiteral::StringLiteral(const std::string& value, int line, int col)
    : value(value) {
    this->line = line; this->column = col;
}
void StringLiteral::accept(ASTVisitor& v) { v.visit(*this); }
void StringLiteral::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "StringLiteral(\"" << value << "\")\n";
}

Identifier::Identifier(const std::string& name, int line, int col)
    : name(name) {
    this->line = line; this->column = col;
}
void Identifier::accept(ASTVisitor& v) { v.visit(*this); }
void Identifier::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "Identifier(" << name << ")\n";
}

BinaryExpr::BinaryExpr(TokenType op, std::unique_ptr<Expression> left,
                        std::unique_ptr<Expression> right, int line, int col)
    : op(op), left(std::move(left)), right(std::move(right)) {
    this->line = line; this->column = col;
}
void BinaryExpr::accept(ASTVisitor& v) { v.visit(*this); }
void BinaryExpr::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "BinaryExpr(" << Token::typeToString(op) << ")\n";
    left->print(os, indent + 1);
    right->print(os, indent + 1);
}

UnaryExpr::UnaryExpr(TokenType op, std::unique_ptr<Expression> operand,
                      int line, int col)
    : op(op), operand(std::move(operand)) {
    this->line = line; this->column = col;
}
void UnaryExpr::accept(ASTVisitor& v) { v.visit(*this); }
void UnaryExpr::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "UnaryExpr(" << Token::typeToString(op) << ")\n";
    operand->print(os, indent + 1);
}

CallExpr::CallExpr(const std::string& callee,
                    std::vector<std::unique_ptr<Expression>> args,
                    int line, int col)
    : callee(callee), arguments(std::move(args)) {
    this->line = line; this->column = col;
}
void CallExpr::accept(ASTVisitor& v) { v.visit(*this); }
void CallExpr::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "CallExpr(" << callee << ")\n";
    for (const auto& arg : arguments) {
        arg->print(os, indent + 1);
    }
}

AssignExpr::AssignExpr(const std::string& name,
                        std::unique_ptr<Expression> value, int line, int col)
    : name(name), value(std::move(value)) {
    this->line = line; this->column = col;
}
void AssignExpr::accept(ASTVisitor& v) { v.visit(*this); }
void AssignExpr::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "Assign(" << name << ")\n";
    value->print(os, indent + 1);
}

// ─── Statement Node Implementations ──────────────────────────────────────────

ExprStatement::ExprStatement(std::unique_ptr<Expression> expr, int line, int col)
    : expression(std::move(expr)) {
    this->line = line; this->column = col;
}
void ExprStatement::accept(ASTVisitor& v) { v.visit(*this); }
void ExprStatement::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "ExprStatement\n";
    expression->print(os, indent + 1);
}

VarDecl::VarDecl(Type type, const std::string& name,
                  std::unique_ptr<Expression> init, int line, int col)
    : type(type), name(name), initializer(std::move(init)) {
    this->line = line; this->column = col;
}
void VarDecl::accept(ASTVisitor& v) { v.visit(*this); }
void VarDecl::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "VarDecl(" << typeToString(type) << " " << name << ")\n";
    if (initializer) {
        initializer->print(os, indent + 1);
    }
}

Block::Block(std::vector<std::unique_ptr<Statement>> stmts, int line, int col)
    : statements(std::move(stmts)) {
    this->line = line; this->column = col;
}
void Block::accept(ASTVisitor& v) { v.visit(*this); }
void Block::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "Block\n";
    for (const auto& stmt : statements) {
        stmt->print(os, indent + 1);
    }
}

IfStatement::IfStatement(std::unique_ptr<Expression> cond,
                          std::unique_ptr<Statement> thenBr,
                          std::unique_ptr<Statement> elseBr, int line, int col)
    : condition(std::move(cond)), thenBranch(std::move(thenBr)),
      elseBranch(std::move(elseBr)) {
    this->line = line; this->column = col;
}
void IfStatement::accept(ASTVisitor& v) { v.visit(*this); }
void IfStatement::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "IfStatement\n";
    printIndent(os, indent + 1); os << "Condition:\n";
    condition->print(os, indent + 2);
    printIndent(os, indent + 1); os << "Then:\n";
    thenBranch->print(os, indent + 2);
    if (elseBranch) {
        printIndent(os, indent + 1); os << "Else:\n";
        elseBranch->print(os, indent + 2);
    }
}

WhileStatement::WhileStatement(std::unique_ptr<Expression> cond,
                                std::unique_ptr<Statement> body, int line, int col)
    : condition(std::move(cond)), body(std::move(body)) {
    this->line = line; this->column = col;
}
void WhileStatement::accept(ASTVisitor& v) { v.visit(*this); }
void WhileStatement::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "WhileStatement\n";
    printIndent(os, indent + 1); os << "Condition:\n";
    condition->print(os, indent + 2);
    printIndent(os, indent + 1); os << "Body:\n";
    body->print(os, indent + 2);
}

ForStatement::ForStatement(std::unique_ptr<Statement> init,
                            std::unique_ptr<Expression> cond,
                            std::unique_ptr<Expression> incr,
                            std::unique_ptr<Statement> body, int line, int col)
    : init(std::move(init)), condition(std::move(cond)),
      increment(std::move(incr)), body(std::move(body)) {
    this->line = line; this->column = col;
}
void ForStatement::accept(ASTVisitor& v) { v.visit(*this); }
void ForStatement::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "ForStatement\n";
    if (init) {
        printIndent(os, indent + 1); os << "Init:\n";
        init->print(os, indent + 2);
    }
    if (condition) {
        printIndent(os, indent + 1); os << "Condition:\n";
        condition->print(os, indent + 2);
    }
    if (increment) {
        printIndent(os, indent + 1); os << "Increment:\n";
        increment->print(os, indent + 2);
    }
    printIndent(os, indent + 1); os << "Body:\n";
    body->print(os, indent + 2);
}

ReturnStatement::ReturnStatement(std::unique_ptr<Expression> value,
                                  int line, int col)
    : value(std::move(value)) {
    this->line = line; this->column = col;
}
void ReturnStatement::accept(ASTVisitor& v) { v.visit(*this); }
void ReturnStatement::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "ReturnStatement\n";
    if (value) {
        value->print(os, indent + 1);
    }
}

// ─── Top-Level Node Implementations ──────────────────────────────────────────

FuncDecl::FuncDecl(Type retType, const std::string& name,
                    std::vector<std::pair<Type, std::string>> params,
                    std::unique_ptr<Block> body, int line, int col)
    : returnType(retType), name(name), parameters(std::move(params)),
      body(std::move(body)) {
    this->line = line; this->column = col;
}
void FuncDecl::accept(ASTVisitor& v) { v.visit(*this); }
void FuncDecl::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "FuncDecl(" << typeToString(returnType) << " " << name << "(";
    for (size_t i = 0; i < parameters.size(); i++) {
        if (i > 0) os << ", ";
        os << typeToString(parameters[i].first) << " " << parameters[i].second;
    }
    os << "))\n";
    if (body) {
        body->print(os, indent + 1);
    } else {
        printIndent(os, indent + 1);
        os << "<extern>\n";
    }
}

void Program::accept(ASTVisitor& v) { v.visit(*this); }
void Program::print(std::ostream& os, int indent) const {
    printIndent(os, indent);
    os << "Program\n";
    for (const auto& decl : declarations) {
        decl->print(os, indent + 1);
    }
}
