#ifndef MINI_C_LEXER_H
#define MINI_C_LEXER_H

#include "lexer/Token.h"
#include <string>
#include <vector>

/**
 * Lexer (Scanner) for Mini-C
 *
 * Performs lexical analysis by converting a raw source string into
 * a sequence of tokens. The lexer handles:
 *   - Single and multi-character operators (+, -, ==, !=, etc.)
 *   - Integer and floating-point literals
 *   - Character and string literals with escape sequences
 *   - Keywords vs identifiers (using a lookup table)
 *   - Whitespace and comment skipping (// and multi-line)
 *   - Source location tracking for error messages
 *
 * The lexer is implemented as a single-pass scanner that reads the
 * source string character by character from left to right.
 */
class Lexer {
public:
    /**
     * Construct a lexer for the given source code.
     * @param source   The complete source text to tokenize
     * @param filename The source file name (used in error messages)
     */
    Lexer(const std::string& source, const std::string& filename);

    /**
     * Tokenize the entire source string.
     * @return A vector of tokens ending with END_OF_FILE
     */
    std::vector<Token> tokenize();

private:
    std::string source;
    std::string filename;
    size_t pos;         // current position in source
    int line;           // current line number (1-based)
    int column;         // current column number (1-based)

    /// Return current character without advancing
    char peek() const;

    /// Return the character after current without advancing
    char peekNext() const;

    /// Consume and return the current character, advancing position
    char advance();

    /// If current char matches expected, consume it and return true
    bool match(char expected);

    /// Returns true if we've consumed the entire source
    bool isAtEnd() const;

    /// Skip whitespace and comments
    void skipWhitespace();

    /// Scan a number literal (integer or float)
    Token scanNumber();

    /// Scan a string literal "..."
    Token scanString();

    /// Scan a character literal '.'
    Token scanChar();

    /// Scan an identifier or keyword
    Token scanIdentifier();

    /// Scan the next token from the source
    Token scanToken();

    /// Report a lexer error and return an UNKNOWN token
    Token makeError(const std::string& message);
};

#endif // MINI_C_LEXER_H
