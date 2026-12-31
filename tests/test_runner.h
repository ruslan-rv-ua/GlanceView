#pragma once

#include <cstdio>

namespace test {

using TestFunction = void (*)();

struct Registration {
    Registration(const char* name, TestFunction function);
};

void reportFailure(const char* file, int line, const char* expression);
void reportSkip(const char* reason);

}  // namespace test

// Keep "TEST_CASE(name)" at the start of a line: CMakeLists.txt finds the tests by it.
#define TEST_CASE(name)                                        \
    static void name();                                        \
    static const test::Registration registration_##name(#name, name); \
    static void name()

#define CHECK(expression)                                          \
    do {                                                           \
        if (!(expression)) {                                       \
            test::reportFailure(__FILE__, __LINE__, #expression);  \
        }                                                          \
    } while (false)

// Ends a test that cannot run on this computer. CTest then reports it as skipped, not as passed.
#define SKIP(reason)              \
    do {                          \
        test::reportSkip(reason); \
        return;                   \
    } while (false)
