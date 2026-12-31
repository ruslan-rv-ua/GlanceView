#include <windows.h>

#include <cstdio>
#include <exception>
#include <string_view>
#include <vector>

#include "test_runner.h"

namespace {

struct TestEntry {
    const char* name;
    test::TestFunction function;
};

std::vector<TestEntry>& entries() {
    static std::vector<TestEntry> list;
    return list;
}

// Keep in step with SKIP_RETURN_CODE in CMakeLists.txt.
constexpr int kSkippedExitCode = 77;

int failures = 0;
bool isSkipped = false;  // the test that ran last

bool runTest(const TestEntry& entry) {
    const int before = failures;
    isSkipped = false;
    try {
        entry.function();
    } catch (const std::exception& error) {
        std::printf("unexpected exception: %s\n", error.what());
        ++failures;
    } catch (...) {
        std::printf("unexpected exception\n");
        ++failures;
    }
    const bool passed = failures == before;
    std::printf("%s %s\n", !passed ? "FAIL" : isSkipped ? "SKIP" : "PASS", entry.name);
    return passed;
}

}  // namespace

namespace test {

Registration::Registration(const char* name, TestFunction function) {
    entries().push_back({name, function});
}

void reportFailure(const char* file, int line, const char* expression) {
    std::printf("%s:%d: check failed: %s\n", file, line, expression);
    ++failures;
}

void reportSkip(const char* reason) {
    std::printf("skipped: %s\n", reason);
    isSkipped = true;
}

}  // namespace test

// glanceview_tests              runs every test
// glanceview_tests --run <name> runs one test; an unknown name is a failure
static int run(int argc, char** argv) {
    if (argc == 3 && std::string_view(argv[1]) == "--run") {
        for (const TestEntry& entry : entries()) {
            if (std::string_view(argv[2]) == entry.name) {
                const bool passed = runTest(entry);
                return !passed ? 1 : isSkipped ? kSkippedExitCode : 0;
            }
        }
        std::printf("no test named %s\n", argv[2]);
        return 1;
    }

    bool allPassed = !entries().empty();
    for (const TestEntry& entry : entries()) {
        allPassed = runTest(entry) && allPassed;
    }
    return allPassed ? 0 : 1;
}

int main(int argc, char** argv) {
    const int exitCode = run(argc, argv);
    // Ends like the program itself (see main.cpp), because a test may leave a thread running.
    std::fflush(stdout);
    TerminateProcess(GetCurrentProcess(), static_cast<UINT>(exitCode));
    return exitCode;
}
