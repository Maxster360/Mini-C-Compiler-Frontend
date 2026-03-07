#include "lexer/Token.h"

/// Reserved keyword table mapping keyword strings to token types
const std::unordered_map<std::string, TokenType> keywords = {
    {"int",    TokenType::INT},
    {"float",  TokenType::FLOAT},
    {"char",   TokenType::CHAR},
    {"void",   TokenType::VOID},
    {"if",     TokenType::IF},
    {"else",   TokenType::ELSE},
    {"while",  TokenType::WHILE},
    {"for",    TokenType::FOR},
    {"return", TokenType::RETURN},
    {"extern", TokenType::EXTERN}
};

Token::Token(TokenType type, const std::string& lexeme, int line, int column)
    : type(type), lexeme(lexeme), line(line), column(column) {}

std::string Token::toString() const {
    return typeToString(type) + " '" + lexeme + "' at " +
           std::to_string(line) + ":" + std::to_string(column);
}

std::string Token::typeToString(TokenType type) {
    switch (type) {
        case TokenType::INTEGER_LITERAL:  return "INTEGER_LITERAL";
        case TokenType::FLOAT_LITERAL:    return "FLOAT_LITERAL";
        case TokenType::CHAR_LITERAL:     return "CHAR_LITERAL";
        case TokenType::STRING_LITERAL:   return "STRING_LITERAL";
        case TokenType::IDENTIFIER:       return "IDENTIFIER";
        case TokenType::INT:              return "INT";
        case TokenType::FLOAT:            return "FLOAT";
        case TokenType::CHAR:             return "CHAR";
        case TokenType::VOID:             return "VOID";
        case TokenType::IF:               return "IF";
        case TokenType::ELSE:             return "ELSE";
        case TokenType::WHILE:            return "WHILE";
        case TokenType::FOR:              return "FOR";
        case TokenType::RETURN:           return "RETURN";
        case TokenType::EXTERN:           return "EXTERN";
        case TokenType::PLUS:             return "PLUS";
        case TokenType::MINUS:            return "MINUS";
        case TokenType::STAR:             return "STAR";
        case TokenType::SLASH:            return "SLASH";
        case TokenType::PERCENT:          return "PERCENT";
        case TokenType::ASSIGN:           return "ASSIGN";
        case TokenType::EQUAL:            return "EQUAL";
        case TokenType::NOT_EQUAL:        return "NOT_EQUAL";
        case TokenType::LESS:             return "LESS";
        case TokenType::GREATER:          return "GREATER";
        case TokenType::LESS_EQUAL:       return "LESS_EQUAL";
        case TokenType::GREATER_EQUAL:    return "GREATER_EQUAL";
        case TokenType::AND:              return "AND";
        case TokenType::OR:               return "OR";
        case TokenType::NOT:              return "NOT";
        case TokenType::LPAREN:           return "LPAREN";
        case TokenType::RPAREN:           return "RPAREN";
        case TokenType::LBRACE:           return "LBRACE";
        case TokenType::RBRACE:           return "RBRACE";
        case TokenType::SEMICOLON:        return "SEMICOLON";
        case TokenType::COMMA:            return "COMMA";
        case TokenType::END_OF_FILE:      return "EOF";
        case TokenType::UNKNOWN:          return "UNKNOWN";
        default:                          return "UNKNOWN";
    }
}
