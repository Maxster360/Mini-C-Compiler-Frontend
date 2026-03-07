#include "codegen/IRGenerator.h"
#include <algorithm>
#include <iomanip>

IRGenerator::IRGenerator()
    : tempCount(0), labelCount(0), stringCount(0) {}

// ─── Helpers ──────────────────────────────────────────────────────────────────

std::string IRGenerator::newTemp() {
    return "%t" + std::to_string(tempCount++);
}

std::string IRGenerator::newLabel(const std::string& prefix) {
    return prefix + "." + std::to_string(labelCount++);
}

void IRGenerator::emit(const std::string& instruction) {
    output << "  " << instruction << "\n";
}

void IRGenerator::emitLabel(const std::string& label) {
    output << label << ":\n";
}

std::string IRGenerator::toLLVMType(Type type) {
    switch (type) {
        case Type::INT:   return "i32";
        case Type::FLOAT: return "double";
        case Type::CHAR:  return "i8";
        case Type::VOID:  return "void";
        default:          return "i32";
    }
}

std::string IRGenerator::getVarType(const std::string& name) const {
    auto it = namedTypes.find(name);
    if (it != namedTypes.end()) return it->second;
    return "i32"; // default
}

// ─── Top-Level Generation ─────────────────────────────────────────────────────

std::string IRGenerator::generate(Program* program) {
    output.str("");
    output.clear();
    externDeclarations.clear();

    // Module header
    output << "; ModuleID = 'mini-c'\n";
    output << "source_filename = \"mini-c\"\n";
    output << "target triple = \"x86_64-pc-linux-gnu\"\n\n";

    program->accept(*this);

    // Emit string constants at module level
    std::string constants;
    for (const auto& sc : stringConstants) {
        constants += sc.second + "\n";
    }

    // Emit extern declarations collected during traversal
    std::string footer;
    if (!externDeclarations.empty()) {
        footer += "\n; External declarations\n";
        for (const auto& decl : externDeclarations) {
            footer += decl + "\n";
        }
    }

    return constants + output.str() + footer;
}

void IRGenerator::visit(Program& node) {
    for (auto& decl : node.declarations) {
        decl->accept(*this);
        output << "\n";
    }
}

// ─── Function Declaration ─────────────────────────────────────────────────────

void IRGenerator::visit(FuncDecl& node) {
    // Extern declaration (no body) → emit 'declare' directive
    if (!node.body) {
        std::string retType = toLLVMType(node.returnType);
        std::string decl = "declare " + retType + " @" + node.name + "(";
        for (size_t i = 0; i < node.parameters.size(); i++) {
            if (i > 0) decl += ", ";
            decl += toLLVMType(node.parameters[i].first);
        }
        decl += ")";
        externDeclarations.push_back(decl);
        return;
    }

    // Reset per-function state
    tempCount = 0;
    namedValues.clear();
    namedTypes.clear();

    // Function signature
    std::string retType = toLLVMType(node.returnType);
    output << "define " << retType << " @" << node.name << "(";

    for (size_t i = 0; i < node.parameters.size(); i++) {
        if (i > 0) output << ", ";
        std::string pType = toLLVMType(node.parameters[i].first);
        output << pType << " %" << node.parameters[i].second << ".param";
    }
    output << ") {\n";

    emitLabel("entry");

    // Allocate stack space for parameters and store the incoming values
    for (const auto& param : node.parameters) {
        std::string pType = toLLVMType(param.first);
        std::string addr = "%" + param.second + ".addr";
        emit(addr + " = alloca " + pType);
        emit("store " + pType + " %" + param.second + ".param, " +
             pType + "* " + addr);
        namedValues[param.second] = addr;
        namedTypes[param.second] = pType;
    }

    // Generate body statements
    for (auto& stmt : node.body->statements) {
        stmt->accept(*this);
    }

    // If function didn't end with a return, add a default one
    if (node.returnType == Type::VOID) {
        emit("ret void");
    } else {
        emit("ret " + retType + " 0");
    }

    output << "}\n";
}

// ─── Expression Visitors ──────────────────────────────────────────────────────

void IRGenerator::visit(IntLiteral& node) {
    lastValue = std::to_string(node.value);
    lastLLVMType = "i32";
}

void IRGenerator::visit(FloatLiteral& node) {
    // LLVM requires hex representation for double constants in some contexts,
    // but decimal works for simple cases
    std::ostringstream oss;
    oss << std::scientific << std::setprecision(6) << node.value;
    lastValue = oss.str();
    lastLLVMType = "double";
}

void IRGenerator::visit(CharLiteral& node) {
    lastValue = std::to_string(static_cast<int>(node.value));
    lastLLVMType = "i8";
}

void IRGenerator::visit(StringLiteral& node) {
    // Create a global string constant
    std::string name = "@.str." + std::to_string(stringCount++);
    std::string escaped;
    for (char c : node.value) {
        if (c == '\n') escaped += "\\0A";
        else if (c == '\t') escaped += "\\09";
        else if (c == '\0') escaped += "\\00";
        else if (c == '\\') escaped += "\\5C";
        else if (c == '"') escaped += "\\22";
        else escaped += c;
    }
    // +1 for null terminator
    int len = static_cast<int>(node.value.size()) + 1;
    std::string decl = name + " = private unnamed_addr constant [" +
                        std::to_string(len) + " x i8] c\"" +
                        escaped + "\\00\"";
    stringConstants.emplace_back(name, decl);

    // Get pointer to first element
    std::string temp = newTemp();
    emit(temp + " = getelementptr [" + std::to_string(len) +
         " x i8], [" + std::to_string(len) + " x i8]* " + name +
         ", i32 0, i32 0");
    lastValue = temp;
    lastLLVMType = "i8*";
}

void IRGenerator::visit(Identifier& node) {
    std::string addr = namedValues[node.name];
    std::string type = getVarType(node.name);
    std::string temp = newTemp();
    emit(temp + " = load " + type + ", " + type + "* " + addr);
    lastValue = temp;
    lastLLVMType = type;
}

void IRGenerator::visit(BinaryExpr& node) {
    node.left->accept(*this);
    std::string leftVal = lastValue;
    std::string leftType = lastLLVMType;

    node.right->accept(*this);
    std::string rightVal = lastValue;
    std::string rightType = lastLLVMType;

    // Type promotion: if one side is double, convert the other
    if (leftType == "double" && rightType != "double") {
        std::string conv = newTemp();
        if (rightType == "i8") {
            std::string ext = newTemp();
            emit(ext + " = sext i8 " + rightVal + " to i32");
            emit(conv + " = sitofp i32 " + ext + " to double");
        } else {
            emit(conv + " = sitofp i32 " + rightVal + " to double");
        }
        rightVal = conv;
        rightType = "double";
    } else if (rightType == "double" && leftType != "double") {
        std::string conv = newTemp();
        if (leftType == "i8") {
            std::string ext = newTemp();
            emit(ext + " = sext i8 " + leftVal + " to i32");
            emit(conv + " = sitofp i32 " + ext + " to double");
        } else {
            emit(conv + " = sitofp i32 " + leftVal + " to double");
        }
        leftVal = conv;
        leftType = "double";
    }
    // Promote i8 to i32 for arithmetic
    if (leftType == "i8") {
        std::string ext = newTemp();
        emit(ext + " = sext i8 " + leftVal + " to i32");
        leftVal = ext; leftType = "i32";
    }
    if (rightType == "i8") {
        std::string ext = newTemp();
        emit(ext + " = sext i8 " + rightVal + " to i32");
        rightVal = ext; rightType = "i32";
    }

    std::string result = newTemp();
    bool isFloat = (leftType == "double");

    switch (node.op) {
        // Arithmetic
        case TokenType::PLUS:
            emit(result + " = " + (isFloat ? "fadd" : "add") +
                 " " + leftType + " " + leftVal + ", " + rightVal);
            lastLLVMType = leftType;
            break;
        case TokenType::MINUS:
            emit(result + " = " + (isFloat ? "fsub" : "sub") +
                 " " + leftType + " " + leftVal + ", " + rightVal);
            lastLLVMType = leftType;
            break;
        case TokenType::STAR:
            emit(result + " = " + (isFloat ? "fmul" : "mul") +
                 " " + leftType + " " + leftVal + ", " + rightVal);
            lastLLVMType = leftType;
            break;
        case TokenType::SLASH:
            emit(result + " = " + (isFloat ? "fdiv" : "sdiv") +
                 " " + leftType + " " + leftVal + ", " + rightVal);
            lastLLVMType = leftType;
            break;
        case TokenType::PERCENT:
            emit(result + " = " + (isFloat ? "frem" : "srem") +
                 " " + leftType + " " + leftVal + ", " + rightVal);
            lastLLVMType = leftType;
            break;

        // Comparison — result is always i1, which we zero-extend to i32
        case TokenType::EQUAL:
        case TokenType::NOT_EQUAL:
        case TokenType::LESS:
        case TokenType::GREATER:
        case TokenType::LESS_EQUAL:
        case TokenType::GREATER_EQUAL: {
            std::string cmpOp;
            if (isFloat) {
                switch (node.op) {
                    case TokenType::EQUAL:         cmpOp = "fcmp oeq"; break;
                    case TokenType::NOT_EQUAL:     cmpOp = "fcmp one"; break;
                    case TokenType::LESS:          cmpOp = "fcmp olt"; break;
                    case TokenType::GREATER:       cmpOp = "fcmp ogt"; break;
                    case TokenType::LESS_EQUAL:    cmpOp = "fcmp ole"; break;
                    case TokenType::GREATER_EQUAL: cmpOp = "fcmp oge"; break;
                    default: break;
                }
            } else {
                switch (node.op) {
                    case TokenType::EQUAL:         cmpOp = "icmp eq"; break;
                    case TokenType::NOT_EQUAL:     cmpOp = "icmp ne"; break;
                    case TokenType::LESS:          cmpOp = "icmp slt"; break;
                    case TokenType::GREATER:       cmpOp = "icmp sgt"; break;
                    case TokenType::LESS_EQUAL:    cmpOp = "icmp sle"; break;
                    case TokenType::GREATER_EQUAL: cmpOp = "icmp sge"; break;
                    default: break;
                }
            }
            std::string cmpResult = result;
            emit(cmpResult + " = " + cmpOp + " " + leftType + " " +
                 leftVal + ", " + rightVal);
            // Extend i1 result to i32 for consistency
            std::string extended = newTemp();
            emit(extended + " = zext i1 " + cmpResult + " to i32");
            result = extended;
            lastLLVMType = "i32";
            break;
        }

        // Logical operators (short-circuit not implemented for simplicity;
        // both operands are always evaluated)
        case TokenType::AND: {
            // (left != 0) & (right != 0)
            std::string l = newTemp();
            std::string r = newTemp();
            emit(l + " = icmp ne i32 " + leftVal + ", 0");
            emit(r + " = icmp ne i32 " + rightVal + ", 0");
            emit(result + " = and i1 " + l + ", " + r);
            std::string ext = newTemp();
            emit(ext + " = zext i1 " + result + " to i32");
            result = ext;
            lastLLVMType = "i32";
            break;
        }
        case TokenType::OR: {
            std::string l = newTemp();
            std::string r = newTemp();
            emit(l + " = icmp ne i32 " + leftVal + ", 0");
            emit(r + " = icmp ne i32 " + rightVal + ", 0");
            emit(result + " = or i1 " + l + ", " + r);
            std::string ext = newTemp();
            emit(ext + " = zext i1 " + result + " to i32");
            result = ext;
            lastLLVMType = "i32";
            break;
        }

        default:
            emit("; unknown binary op");
            lastLLVMType = "i32";
            break;
    }

    lastValue = result;
}

void IRGenerator::visit(UnaryExpr& node) {
    node.operand->accept(*this);
    std::string val = lastValue;
    std::string type = lastLLVMType;

    std::string result = newTemp();

    switch (node.op) {
        case TokenType::MINUS:
            if (type == "double") {
                emit(result + " = fneg double " + val);
            } else {
                emit(result + " = sub i32 0, " + val);
            }
            lastValue = result;
            break;

        case TokenType::NOT: {
            std::string cmp = newTemp();
            if (type == "double") {
                emit(cmp + " = fcmp oeq double " + val + ", 0.0");
            } else {
                emit(cmp + " = icmp eq " + type + " " + val + ", 0");
            }
            emit(result + " = zext i1 " + cmp + " to i32");
            lastValue = result;
            lastLLVMType = "i32";
            break;
        }

        default:
            emit("; unknown unary op");
            break;
    }
}

void IRGenerator::visit(CallExpr& node) {
    // Evaluate arguments
    std::vector<std::pair<std::string, std::string>> args; // (type, value)
    for (auto& arg : node.arguments) {
        arg->accept(*this);
        args.emplace_back(lastLLVMType, lastValue);
    }

    // Build argument list string
    std::string retType = toLLVMType(node.resolvedType);
    std::string argList;
    for (size_t i = 0; i < args.size(); i++) {
        if (i > 0) argList += ", ";
        argList += args[i].first + " " + args[i].second;
    }

    if (retType == "void") {
        emit("call void @" + node.callee + "(" + argList + ")");
        lastValue = "";
        lastLLVMType = "void";
    } else {
        std::string result = newTemp();
        emit(result + " = call " + retType + " @" + node.callee +
             "(" + argList + ")");
        lastValue = result;
        lastLLVMType = retType;
    }
}

void IRGenerator::visit(AssignExpr& node) {
    node.value->accept(*this);
    std::string val = lastValue;
    std::string type = getVarType(node.name);
    std::string addr = namedValues[node.name];

    // Type conversion if needed
    if (type != lastLLVMType) {
        std::string conv = newTemp();
        if (type == "double" && lastLLVMType == "i32") {
            emit(conv + " = sitofp i32 " + val + " to double");
            val = conv;
        } else if (type == "i32" && lastLLVMType == "double") {
            emit(conv + " = fptosi double " + val + " to i32");
            val = conv;
        } else if (type == "i32" && lastLLVMType == "i8") {
            emit(conv + " = sext i8 " + val + " to i32");
            val = conv;
        }
    }

    emit("store " + type + " " + val + ", " + type + "* " + addr);
    lastValue = val;
    lastLLVMType = type;
}

// ─── Statement Visitors ──────────────────────────────────────────────────────

void IRGenerator::visit(ExprStatement& node) {
    node.expression->accept(*this);
}

void IRGenerator::visit(VarDecl& node) {
    std::string type = toLLVMType(node.type);
    std::string addr = "%" + node.name + ".addr";

    emit(addr + " = alloca " + type);
    namedValues[node.name] = addr;
    namedTypes[node.name] = type;

    if (node.initializer) {
        node.initializer->accept(*this);
        std::string val = lastValue;

        // Type conversion if needed
        if (type != lastLLVMType) {
            std::string conv = newTemp();
            if (type == "double" && lastLLVMType == "i32") {
                emit(conv + " = sitofp i32 " + val + " to double");
                val = conv;
            } else if (type == "i32" && lastLLVMType == "double") {
                emit(conv + " = fptosi double " + val + " to i32");
                val = conv;
            } else if (type == "i32" && lastLLVMType == "i8") {
                emit(conv + " = sext i8 " + val + " to i32");
                val = conv;
            }
        }

        emit("store " + type + " " + val + ", " + type + "* " + addr);
    }
}

void IRGenerator::visit(Block& node) {
    for (auto& stmt : node.statements) {
        stmt->accept(*this);
    }
}

void IRGenerator::visit(IfStatement& node) {
    // Evaluate condition
    node.condition->accept(*this);
    std::string condVal = lastValue;

    // Convert to i1 if needed
    std::string condBool = newTemp();
    if (lastLLVMType == "double") {
        emit(condBool + " = fcmp one double " + condVal + ", 0.0");
    } else {
        emit(condBool + " = icmp ne " + lastLLVMType + " " + condVal + ", 0");
    }

    std::string thenLabel = newLabel("if.then");
    std::string elseLabel = newLabel("if.else");
    std::string endLabel = newLabel("if.end");

    if (node.elseBranch) {
        emit("br i1 " + condBool + ", label %" + thenLabel +
             ", label %" + elseLabel);
    } else {
        emit("br i1 " + condBool + ", label %" + thenLabel +
             ", label %" + endLabel);
    }

    // Then branch
    emitLabel(thenLabel);
    node.thenBranch->accept(*this);
    emit("br label %" + endLabel);

    // Else branch
    if (node.elseBranch) {
        emitLabel(elseLabel);
        node.elseBranch->accept(*this);
        emit("br label %" + endLabel);
    }

    emitLabel(endLabel);
}

void IRGenerator::visit(WhileStatement& node) {
    std::string condLabel = newLabel("while.cond");
    std::string bodyLabel = newLabel("while.body");
    std::string endLabel = newLabel("while.end");

    emit("br label %" + condLabel);

    // Condition
    emitLabel(condLabel);
    node.condition->accept(*this);
    std::string condVal = lastValue;
    std::string condBool = newTemp();
    if (lastLLVMType == "double") {
        emit(condBool + " = fcmp one double " + condVal + ", 0.0");
    } else {
        emit(condBool + " = icmp ne " + lastLLVMType + " " + condVal + ", 0");
    }
    emit("br i1 " + condBool + ", label %" + bodyLabel +
         ", label %" + endLabel);

    // Body
    emitLabel(bodyLabel);
    node.body->accept(*this);
    emit("br label %" + condLabel);

    emitLabel(endLabel);
}

void IRGenerator::visit(ForStatement& node) {
    std::string condLabel = newLabel("for.cond");
    std::string bodyLabel = newLabel("for.body");
    std::string incrLabel = newLabel("for.incr");
    std::string endLabel = newLabel("for.end");

    // Initializer
    if (node.init) node.init->accept(*this);

    emit("br label %" + condLabel);

    // Condition
    emitLabel(condLabel);
    if (node.condition) {
        node.condition->accept(*this);
        std::string condVal = lastValue;
        std::string condBool = newTemp();
        if (lastLLVMType == "double") {
            emit(condBool + " = fcmp one double " + condVal + ", 0.0");
        } else {
            emit(condBool + " = icmp ne " + lastLLVMType + " " +
                 condVal + ", 0");
        }
        emit("br i1 " + condBool + ", label %" + bodyLabel +
             ", label %" + endLabel);
    } else {
        emit("br label %" + bodyLabel); // infinite loop if no condition
    }

    // Body
    emitLabel(bodyLabel);
    node.body->accept(*this);
    emit("br label %" + incrLabel);

    // Increment
    emitLabel(incrLabel);
    if (node.increment) node.increment->accept(*this);
    emit("br label %" + condLabel);

    emitLabel(endLabel);
}

void IRGenerator::visit(ReturnStatement& node) {
    if (node.value) {
        node.value->accept(*this);
        emit("ret " + lastLLVMType + " " + lastValue);
    } else {
        emit("ret void");
    }
}
