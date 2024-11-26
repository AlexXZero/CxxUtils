#include "UTest.hpp"
#include <CxxUtils/stacktrace.h>
#include <CxxUtils/exception.h>
#include <sstream>
#include <cstdint>

[[gnu::noinline]] CxxUtils::StackTrace<> helperFunction1() {
    CxxUtils::StackTrace stackTrace;
    return stackTrace;
}

[[gnu::noinline]] void helperFunction2() {
    throw CxxUtils::Exception("helperFunction2 exception");
}

[[gnu::noinline]] void helperFunction3() {
    helperFunction2();
}

UTEST(StackTrace)
{
    // Given:
    auto stackTrace = helperFunction1();

    // When:
    std::ostringstream ossStackTrace;
    ossStackTrace << stackTrace;
    const auto stackTraceString = ossStackTrace.str();

    // Then:
    // Ensure the stack trace string contains at least a couple of expected entry (e.g., contains 'main' and a specific helper function name)
    UTEST_ASSERT_TRUE(stackTraceString.find("helperFunction1") != std::string::npos);
    UTEST_ASSERT_TRUE(stackTraceString.find("main") != std::string::npos);
    std::cerr << stackTrace;
}

UTEST(ExceptionStackTrace)
{
    // When:
    try {
        helperFunction3();
    }

    // Then:
    catch (const CxxUtils::Exception& exception) {
        std::ostringstream ossStackTrace;
        ossStackTrace << exception.stacktrace();
        const auto stackTraceString = ossStackTrace.str();

        UTEST_ASSERT_TRUE(stackTraceString.find("helperFunction2") != std::string::npos);
        std::cerr << exception.stacktrace();
    }
}
