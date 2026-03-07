#ifndef MINI_C_TEST_MAIN_H
#define MINI_C_TEST_MAIN_H

/**
 * Lightweight Test Framework for Mini-C Compiler
 *
 * Provides simple macros for writing and running unit tests without
 * external dependencies. Each test is a function registered via TEST()
 * and executed via RUN_ALL_TESTS().
 */

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <sstream>
#include <type_traits>

// Helper to print enum values as integers in assertion messages
template<typename T>
inline auto printable(const T& val)
    -> typename std::enable_if<std::is_enum<T>::value, int>::type {
    return static_cast<int>(val);
}

template<typename T>
inline auto printable(const T& val)
    -> typename std::enable_if<!std::is_enum<T>::value, const T&>::type {
    return val;
}

// Test registry (global)
struct TestCase {
    std::string name;
    std::function<void()> func;
};

inline std::vector<TestCase>& getTests() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& getFailCount() {
    static int count = 0;
    return count;
}

// Register a test function
#define TEST(name)                                                          \
    void test_##name();                                                     \
    static bool _reg_##name = [] {                                          \
        getTests().push_back({#name, test_##name});                         \
        return true;                                                        \
    }();                                                                    \
    void test_##name()

// Assertion macros
#define ASSERT_TRUE(expr)                                                   \
    do {                                                                    \
        if (!(expr)) {                                                      \
            std::cerr << "  FAIL: " << __FILE__ << ":" << __LINE__          \
                      << ": ASSERT_TRUE(" #expr ") failed\n";              \
            getFailCount()++;                                               \
            return;                                                         \
        }                                                                   \
    } while (0)

#define ASSERT_FALSE(expr)                                                  \
    do {                                                                    \
        if (expr) {                                                         \
            std::cerr << "  FAIL: " << __FILE__ << ":" << __LINE__          \
                      << ": ASSERT_FALSE(" #expr ") failed\n";             \
            getFailCount()++;                                               \
            return;                                                         \
        }                                                                   \
    } while (0)

#define ASSERT_EQ(a, b)                                                     \
    do {                                                                    \
        auto _a = (a); auto _b = (b);                                       \
        if (_a != _b) {                                                     \
            std::cerr << "  FAIL: " << __FILE__ << ":" << __LINE__          \
                      << ": ASSERT_EQ(" #a ", " #b ") failed\n"            \
                      << "    got:      " << printable(_a) << "\n"          \
                      << "    expected: " << printable(_b) << "\n";         \
            getFailCount()++;                                               \
            return;                                                         \
        }                                                                   \
    } while (0)

#define ASSERT_NE(a, b)                                                     \
    do {                                                                    \
        if ((a) == (b)) {                                                   \
            std::cerr << "  FAIL: " << __FILE__ << ":" << __LINE__          \
                      << ": ASSERT_NE(" #a ", " #b ") failed\n";           \
            getFailCount()++;                                               \
            return;                                                         \
        }                                                                   \
    } while (0)

#define ASSERT_THROWS(expr)                                                 \
    do {                                                                    \
        bool threw = false;                                                 \
        try { expr; } catch (...) { threw = true; }                         \
        if (!threw) {                                                       \
            std::cerr << "  FAIL: " << __FILE__ << ":" << __LINE__          \
                      << ": ASSERT_THROWS(" #expr ") did not throw\n";     \
            getFailCount()++;                                               \
            return;                                                         \
        }                                                                   \
    } while (0)

// Run all registered tests
#define RUN_ALL_TESTS()                                                     \
    int main() {                                                            \
        int passed = 0;                                                     \
        int failed = 0;                                                     \
        for (auto& t : getTests()) {                                        \
            int before = getFailCount();                                    \
            std::cout << "[ RUN  ] " << t.name << "\n";                     \
            t.func();                                                       \
            if (getFailCount() == before) {                                 \
                std::cout << "[ PASS ] " << t.name << "\n";                 \
                passed++;                                                   \
            } else {                                                        \
                std::cout << "[ FAIL ] " << t.name << "\n";                 \
                failed++;                                                   \
            }                                                               \
        }                                                                   \
        std::cout << "\n" << passed << " passed, "                          \
                  << failed << " failed, "                                  \
                  << (passed + failed) << " total\n";                       \
        return failed > 0 ? 1 : 0;                                         \
    }

#endif // MINI_C_TEST_MAIN_H
