#pragma once

// A very small test framework: tests register themselves, CHECK records a
// failure without stopping the test, and the runner prints a summary.

#include <functional>
#include <iostream>
#include <string>
#include <vector>

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& test_registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& test_failures() {
    static int failures = 0;
    return failures;
}

inline int& test_checks() {
    static int checks = 0;
    return checks;
}

struct TestRegistrar {
    TestRegistrar(const std::string& name, std::function<void()> body) {
        test_registry().push_back(TestCase{name, std::move(body)});
    }
};

#define TEST_JOIN2(a, b) a##b
#define TEST_JOIN(a, b) TEST_JOIN2(a, b)
#define TEST(name)                                                            \
    static void TEST_JOIN(test_fn_, __LINE__)();                              \
    static TestRegistrar TEST_JOIN(test_reg_, __LINE__)(name, TEST_JOIN(test_fn_, __LINE__)); \
    static void TEST_JOIN(test_fn_, __LINE__)()

#define CHECK(cond)                                                           \
    do {                                                                      \
        ++test_checks();                                                      \
        if (!(cond)) {                                                        \
            ++test_failures();                                                \
            std::cout << "    FAILED: " #cond "  (" __FILE__ ":" << __LINE__ << ")\n"; \
        }                                                                     \
    } while (0)

#define CHECK_EQ(a, b)                                                        \
    do {                                                                      \
        ++test_checks();                                                      \
        const auto check_a_ = (a); /* copies: (a) may point into a temporary */ \
        const auto check_b_ = (b);                                            \
        if (!(check_a_ == check_b_)) {                                        \
            ++test_failures();                                                \
            std::cout << "    FAILED: " #a " == " #b "  got [" << check_a_ << "] vs [" \
                      << check_b_ << "]  (" __FILE__ ":" << __LINE__ << ")\n"; \
        }                                                                     \
    } while (0)

#define CHECK_THROWS(expr, ExceptionType)                                     \
    do {                                                                      \
        ++test_checks();                                                      \
        bool thrown_ = false;                                                 \
        try {                                                                 \
            expr;                                                             \
        } catch (const ExceptionType&) {                                      \
            thrown_ = true;                                                   \
        } catch (...) {                                                       \
        }                                                                     \
        if (!thrown_) {                                                       \
            ++test_failures();                                                \
            std::cout << "    FAILED: " #expr " should throw " #ExceptionType \
                      << "  (" __FILE__ ":" << __LINE__ << ")\n";             \
        }                                                                     \
    } while (0)
