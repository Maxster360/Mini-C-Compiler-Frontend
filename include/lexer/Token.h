#ifndef MINI_C_TOKEN_H
#define MINI_C_TOKEN_H

#include <string>
#include <unordered_map>

/**
 * Token Types for Mini-C
 *
 * The lexer produces a stream of tokens that the parser consumes.
 * Each token has a type, a lexeme (the actual text), and a source location.
 */
enum class TokenType {
    // Literals
    INTEGER_LITERAL,    // 42, 0, 100
    FLOAT_LITERAL,      // 3.14, 0.5
    CHAR_LITERAL,       // 'a', '\n'
    STRING_LITERAL,     // "hello"

    // Identifier
    IDENTIFIER,         // variable/function names

    // Type keywords
    INT,                // int
    FLOAT,              // float
    CHAR,               // char
    VOID,               // void

    // Control flow keywords
    IF,                 // if
    ELSE,               // else
    WHILE,              // while
    FOR,                // for
    RETURN,             // return
    EXTERN,             // extern

    // Arithmetic operators
    PLUS,               // +
    MINUS,              // -
    STAR,               // *
    SLASH,              // /
    PERCENT,            // %

    // Assignment
    ASSIGN,             // =

    // Comparison operators
    EQUAL,              // ==
    NOT_EQUAL,          // !=
    LESS,               // <
    GREATER,            // >
    LESS_EQUAL,         // <=
    GREATER_EQUAL,      // >=

    // Logical operators
    AND,                // &&
    OR,                 // ||
    NOT,                // !

    // Punctuation
    LPAREN,             // (
    RPAREN,             // )
    LBRACE,             // {
    RBRACE,             // }
    SEMICOLON,          // ;
    COMMA,              // ,

    // Special
    END_OF_FILE,
    UNKNOWN
};

/**
 * Token represents a single lexical unit from the source code.
 * Stores the token type, the original text (lexeme), and its
 * position in the source file for error reporting.
 */
struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;

    Token(TokenType type, const std::string& lexeme, int line, int column);

    /// Human-readable string representation for debugging
    std::string toString() const;

    /// Convert a TokenType enum value to its string name
    static std::string typeToString(TokenType type);
};

/// Map of reserved keywords to their token types
extern const std::unordered_map<std::string, TokenType> keywords;

#endif // MINI_C_TOKEN_H
