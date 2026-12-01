// Runs every registered test and prints a summary. Exit code 0 = all passed.

#include "TestFramework.h"

#include <exception>

int main(int argc, char** argv) {
    const std::string filter = argc > 1 ? argv[1] : "";
    int run = 0;
    for (const TestCase& test : test_registry()) {
        if (!filter.empty() && test.name.find(filter) == std::string::npos) {
            continue;
        }
        const int before = test_failures();
        try {
            test.body();
        } catch (const std::exception& error) {
            ++test_failures();
            std::cout << "    FAILED: unexpected exception: " << error.what() << '\n';
        }
        std::cout << (test_failures() == before ? "[ ok ] " : "[FAIL] ") << test.name << '\n';
        ++run;
    }
    std::cout << '\n'
              << run << " tests, " << test_checks() << " checks, " << test_failures()
              << " failures\n";
    return test_failures() == 0 ? 0 : 1;
}
