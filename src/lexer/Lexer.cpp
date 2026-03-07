#include "lexer/Lexer.h"
#include <iostream>
#include <cctype>

Lexer::Lexer(const std::string& source, const std::string& filename)
    : source(source), filename(filename), pos(0), line(1), column(1) {}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (!isAtEnd()) {
        skipWhitespace();
        if (!isAtEnd()) {
            Token tok = scanToken();
            tokens.push_back(tok);
        }
    }

    tokens.emplace_back(TokenType::END_OF_FILE, "", line, column);
    return tokens;
}

char Lexer::peek() const {
    if (isAtEnd()) return '\0';
    return source[pos];
}

char Lexer::peekNext() const {
    if (pos + 1 >= source.size()) return '\0';
    return source[pos + 1];
}

char Lexer::advance() {
    char c = source[pos++];
    if (c == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }
    return c;
}

bool Lexer::match(char expected) {
    if (isAtEnd() || source[pos] != expected) return false;
    advance();
    return true;
}

bool Lexer::isAtEnd() const {
    return pos >= source.size();
}

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        char c = peek();

        // Skip whitespace characters
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
            continue;
        }

        // Skip single-line comments: // ...
        if (c == '/' && peekNext() == '/') {
            while (!isAtEnd() && peek() != '\n') {
                advance();
            }
            continue;
        }

        // Skip multi-line comments: /* ... */
        if (c == '/' && peekNext() == '*') {
            advance(); // consume /
            advance(); // consume *
            while (!isAtEnd()) {
                if (peek() == '*' && peekNext() == '/') {
                    advance(); // consume *
                    advance(); // consume /
                    break;
                }
                advance();
            }
            continue;
        }

        break;
    }
}

Token Lexer::scanNumber() {
    int startCol = column;
    std::string num;
    bool isFloat = false;

    // Consume integer part
    while (!isAtEnd() && std::isdigit(peek())) {
        num += advance();
    }

    // Check for decimal point (float literal)
    if (!isAtEnd() && peek() == '.' && std::isdigit(peekNext())) {
        isFloat = true;
        num += advance(); // consume '.'
        while (!isAtEnd() && std::isdigit(peek())) {
            num += advance();
        }
    }

    return Token(isFloat ? TokenType::FLOAT_LITERAL : TokenType::INTEGER_LITERAL,
                 num, line, startCol);
}

Token Lexer::scanString() {
    int startLine = line;
    int startCol = column;
    advance(); // consume opening quote

    std::string value;
    while (!isAtEnd() && peek() != '"') {
        if (peek() == '\n') {
            return makeError("unterminated string literal");
        }
        // Handle escape sequences
        if (peek() == '\\') {
            advance(); // consume backslash
            if (isAtEnd()) return makeError("unterminated escape sequence");
            char escaped = advance();
            switch (escaped) {
                case 'n':  value += '\n'; break;
                case 't':  value += '\t'; break;
                case '\\': value += '\\'; break;
                case '"':  value += '"';  break;
                case '0':  value += '\0'; break;
                default:   value += escaped; break;
            }
        } else {
            value += advance();
        }
    }

    if (isAtEnd()) {
        return makeError("unterminated string literal");
    }

    advance(); // consume closing quote
    return Token(TokenType::STRING_LITERAL, value, startLine, startCol);
}

Token Lexer::scanChar() {
    int startCol = column;
    advance(); // consume opening quote

    if (isAtEnd()) return makeError("unterminated character literal");

    std::string value;
    if (peek() == '\\') {
        advance(); // consume backslash
        if (isAtEnd()) return makeError("unterminated escape sequence");
        char escaped = advance();
        switch (escaped) {
            case 'n':  value += '\n'; break;
            case 't':  value += '\t'; break;
            case '\\': value += '\\'; break;
            case '\'': value += '\''; break;
            case '0':  value += '\0'; break;
            default:   value += escaped; break;
        }
    } else {
        value += advance();
    }

    if (isAtEnd() || peek() != '\'') {
        return makeError("unterminated character literal");
    }
    advance(); // consume closing quote

    return Token(TokenType::CHAR_LITERAL, value, line, startCol);
}

Token Lexer::scanIdentifier() {
    int startCol = column;
    std::string id;

    while (!isAtEnd() && (std::isalnum(peek()) || peek() == '_')) {
        id += advance();
    }

    // Check if the identifier is a reserved keyword
    auto it = keywords.find(id);
    if (it != keywords.end()) {
        return Token(it->second, id, line, startCol);
    }

    return Token(TokenType::IDENTIFIER, id, line, startCol);
}

Token Lexer::scanToken() {
    char c = peek();

    // Number literals
    if (std::isdigit(c)) {
        return scanNumber();
    }

    // Identifiers and keywords
    if (std::isalpha(c) || c == '_') {
        return scanIdentifier();
    }

    // String literals
    if (c == '"') {
        return scanString();
    }

    // Character literals
    if (c == '\'') {
        return scanChar();
    }

    int startCol = column;
    advance(); // consume the character

    // Single and multi-character operators / punctuation
    switch (c) {
        case '+': return Token(TokenType::PLUS, "+", line, startCol);
        case '-': return Token(TokenType::MINUS, "-", line, startCol);
        case '*': return Token(TokenType::STAR, "*", line, startCol);
        case '/': return Token(TokenType::SLASH, "/", line, startCol);
        case '%': return Token(TokenType::PERCENT, "%", line, startCol);
        case '(': return Token(TokenType::LPAREN, "(", line, startCol);
        case ')': return Token(TokenType::RPAREN, ")", line, startCol);
        case '{': return Token(TokenType::LBRACE, "{", line, startCol);
        case '}': return Token(TokenType::RBRACE, "}", line, startCol);
        case ';': return Token(TokenType::SEMICOLON, ";", line, startCol);
        case ',': return Token(TokenType::COMMA, ",", line, startCol);

        // Two-character operators
        case '=':
            if (match('=')) return Token(TokenType::EQUAL, "==", line, startCol);
            return Token(TokenType::ASSIGN, "=", line, startCol);
        case '!':
            if (match('=')) return Token(TokenType::NOT_EQUAL, "!=", line, startCol);
            return Token(TokenType::NOT, "!", line, startCol);
        case '<':
            if (match('=')) return Token(TokenType::LESS_EQUAL, "<=", line, startCol);
            return Token(TokenType::LESS, "<", line, startCol);
        case '>':
            if (match('=')) return Token(TokenType::GREATER_EQUAL, ">=", line, startCol);
            return Token(TokenType::GREATER, ">", line, startCol);
        case '&':
            if (match('&')) return Token(TokenType::AND, "&&", line, startCol);
            return makeError("unexpected character '&' (did you mean '&&'?)");
        case '|':
            if (match('|')) return Token(TokenType::OR, "||", line, startCol);
            return makeError("unexpected character '|' (did you mean '||'?)");

        default:
            return makeError("unexpected character '" + std::string(1, c) + "'");
    }
}

Token Lexer::makeError(const std::string& message) {
    std::cerr << filename << ":" << line << ":" << column
              << ": error: " << message << std::endl;
    return Token(TokenType::UNKNOWN, message, line, column);
}
