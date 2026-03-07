cmake_minimum_required(VERSION 3.16)
project(MiniCCompiler VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Collect all library source files (everything in src/ except main.cpp)
file(GLOB_RECURSE LIB_SOURCES
    "src/lexer/*.cpp"
    "src/parser/*.cpp"
    "src/semantic/*.cpp"
    "src/codegen/*.cpp"
    "src/optimizer/*.cpp"
)

# Build compiler core as a static library (used by both driver and tests)
add_library(mini-c-lib STATIC ${LIB_SOURCES})
target_include_directories(mini-c-lib PUBLIC ${CMAKE_SOURCE_DIR}/include)

# Main compiler executable
add_executable(mini-c src/main.cpp)
target_link_libraries(mini-c PRIVATE mini-c-lib)

# Unit tests
option(BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
