# Unit tests for each compiler stage
# Tests link against mini-c-lib to access compiler internals

# Lexer tests
add_executable(test_lexer test_lexer.cpp)
target_link_libraries(test_lexer PRIVATE mini-c-lib)
add_test(NAME LexerTests COMMAND test_lexer)

# Parser tests
add_executable(test_parser test_parser.cpp)
target_link_libraries(test_parser PRIVATE mini-c-lib)
add_test(NAME ParserTests COMMAND test_parser)

# Code generation tests
add_executable(test_codegen test_codegen.cpp)
target_link_libraries(test_codegen PRIVATE mini-c-lib)
add_test(NAME CodegenTests COMMAND test_codegen)

# Optimizer tests
add_executable(test_optimizer test_optimizer.cpp)
target_link_libraries(test_optimizer PRIVATE mini-c-lib)
add_test(NAME OptimizerTests COMMAND test_optimizer)
