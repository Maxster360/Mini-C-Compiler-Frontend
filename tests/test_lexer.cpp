#include "test_main.h"
#include "lexer/Lexer.h"

// ── Helper: tokenize a string and return the token vector ────────────────────

static std::vector<Token> lex(const std::string& src) {
    Lexer lexer(src, "test.mc");
    return lexer.tokenize();
}

// ── Basic Token Tests ────────────────────────────────────────────────────────

TEST(LexerEmptyInput) {
    auto tokens = lex("");
    ASSERT_EQ(tokens.size(), (size_t)1);
    ASSERT_EQ(tokens[0].type, TokenType::END_OF_FILE);
}

TEST(LexerIntegerLiteral) {
    auto tokens = lex("42");
    ASSERT_EQ(tokens.size(), (size_t)2); // INTEGER_LITERAL + EOF
    ASSERT_EQ(tokens[0].type, TokenType::INTEGER_LITERAL);
    ASSERT_EQ(tokens[0].lexeme, "42");
}

TEST(LexerFloatLiteral) {
    auto tokens = lex("3.14");
    ASSERT_EQ(tokens[0].type, TokenType::FLOAT_LITERAL);
    ASSERT_EQ(tokens[0].lexeme, "3.14");
}

TEST(LexerStringLiteral) {
    auto tokens = lex("\"hello\"");
    ASSERT_EQ(tokens[0].type, TokenType::STRING_LITERAL);
    ASSERT_EQ(tokens[0].lexeme, "hello");
}

TEST(LexerCharLiteral) {
    auto tokens = lex("'a'");
    ASSERT_EQ(tokens[0].type, TokenType::CHAR_LITERAL);
    ASSERT_EQ(tokens[0].lexeme, "a");
}

TEST(LexerEscapeSequences) {
    auto tokens = lex("\"line\\n\"");
    ASSERT_EQ(tokens[0].type, TokenType::STRING_LITERAL);
    // The lexer converts \n to actual newline
    ASSERT_EQ(tokens[0].lexeme, std::string("line\n"));
}

// ── Keyword Tests ────────────────────────────────────────────────────────────

TEST(LexerKeywords) {
    auto tokens = lex("int float char void if else while for return");
    ASSERT_EQ(tokens[0].type, TokenType::INT);
    ASSERT_EQ(tokens[1].type, TokenType::FLOAT);
    ASSERT_EQ(tokens[2].type, TokenType::CHAR);
    ASSERT_EQ(tokens[3].type, TokenType::VOID);
    ASSERT_EQ(tokens[4].type, TokenType::IF);
    ASSERT_EQ(tokens[5].type, TokenType::ELSE);
    ASSERT_EQ(tokens[6].type, TokenType::WHILE);
    ASSERT_EQ(tokens[7].type, TokenType::FOR);
    ASSERT_EQ(tokens[8].type, TokenType::RETURN);
}

TEST(LexerIdentifiers) {
    auto tokens = lex("foo bar_baz x1");
    ASSERT_EQ(tokens[0].type, TokenType::IDENTIFIER);
    ASSERT_EQ(tokens[0].lexeme, "foo");
    ASSERT_EQ(tokens[1].type, TokenType::IDENTIFIER);
    ASSERT_EQ(tokens[1].lexeme, "bar_baz");
    ASSERT_EQ(tokens[2].type, TokenType::IDENTIFIER);
    ASSERT_EQ(tokens[2].lexeme, "x1");
}

// ── Operator Tests ───────────────────────────────────────────────────────────

TEST(LexerArithmeticOps) {
    auto tokens = lex("+ - * / %");
    ASSERT_EQ(tokens[0].type, TokenType::PLUS);
    ASSERT_EQ(tokens[1].type, TokenType::MINUS);
    ASSERT_EQ(tokens[2].type, TokenType::STAR);
    ASSERT_EQ(tokens[3].type, TokenType::SLASH);
    ASSERT_EQ(tokens[4].type, TokenType::PERCENT);
}

TEST(LexerComparisonOps) {
    auto tokens = lex("== != < > <= >=");
    ASSERT_EQ(tokens[0].type, TokenType::EQUAL);
    ASSERT_EQ(tokens[1].type, TokenType::NOT_EQUAL);
    ASSERT_EQ(tokens[2].type, TokenType::LESS);
    ASSERT_EQ(tokens[3].type, TokenType::GREATER);
    ASSERT_EQ(tokens[4].type, TokenType::LESS_EQUAL);
    ASSERT_EQ(tokens[5].type, TokenType::GREATER_EQUAL);
}

TEST(LexerLogicalOps) {
    auto tokens = lex("&& || !");
    ASSERT_EQ(tokens[0].type, TokenType::AND);
    ASSERT_EQ(tokens[1].type, TokenType::OR);
    ASSERT_EQ(tokens[2].type, TokenType::NOT);
}

// ── Comment Handling ─────────────────────────────────────────────────────────

TEST(LexerSingleLineComment) {
    auto tokens = lex("42 // this is a comment\n10");
    ASSERT_EQ(tokens[0].type, TokenType::INTEGER_LITERAL);
    ASSERT_EQ(tokens[0].lexeme, "42");
    ASSERT_EQ(tokens[1].type, TokenType::INTEGER_LITERAL);
    ASSERT_EQ(tokens[1].lexeme, "10");
}

TEST(LexerMultiLineComment) {
    auto tokens = lex("42 /* comment\nspanning\nlines */ 10");
    ASSERT_EQ(tokens[0].type, TokenType::INTEGER_LITERAL);
    ASSERT_EQ(tokens[0].lexeme, "42");
    ASSERT_EQ(tokens[1].type, TokenType::INTEGER_LITERAL);
    ASSERT_EQ(tokens[1].lexeme, "10");
}

// ── Full Program Tokenization ────────────────────────────────────────────────

TEST(LexerFullProgram) {
    auto tokens = lex("int main() { return 0; }");
    ASSERT_EQ(tokens[0].type, TokenType::INT);
    ASSERT_EQ(tokens[1].type, TokenType::IDENTIFIER);
    ASSERT_EQ(tokens[1].lexeme, "main");
    ASSERT_EQ(tokens[2].type, TokenType::LPAREN);
    ASSERT_EQ(tokens[3].type, TokenType::RPAREN);
    ASSERT_EQ(tokens[4].type, TokenType::LBRACE);
    ASSERT_EQ(tokens[5].type, TokenType::RETURN);
    ASSERT_EQ(tokens[6].type, TokenType::INTEGER_LITERAL);
    ASSERT_EQ(tokens[7].type, TokenType::SEMICOLON);
    ASSERT_EQ(tokens[8].type, TokenType::RBRACE);
    ASSERT_EQ(tokens[9].type, TokenType::END_OF_FILE);
}

TEST(LexerLineTracking) {
    auto tokens = lex("int\nx");
    ASSERT_EQ(tokens[0].line, 1);
    ASSERT_EQ(tokens[1].line, 2);
}

RUN_ALL_TESTS()
