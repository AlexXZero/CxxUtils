#include "UTest.hpp"
#include <CxxUtils/exception.h>

UTEST(TestException)
{
    // Given:
    constexpr auto expectedFunc = __PRETTY_FUNCTION__;
    constexpr auto expectedFile = __FILE__;
    constexpr auto expectedLine = __LINE__ + 4;

    // When:
    try {
        throw CxxUtils::Exception("test exception");
    }

    // Then:
    catch (const CxxUtils::Exception& exception) {
        UTEST_ASSERT_EQUAL(expectedFunc, exception.function());
        UTEST_ASSERT_EQUAL(expectedFile, exception.file());
        UTEST_ASSERT_EQUAL(expectedLine, exception.line());
    }
}
