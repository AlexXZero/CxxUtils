#include "UTest.hpp"
#include <CxxUtils/unicode.h>

UTEST(TestString2WideStringConversion)
{
    // Given:
    const std::string cTestString = "Test String";

    // When:
    const std::wstring wideString = CxxUtils::s2ws(cTestString);

    // Then:
    UTEST_ASSERT_EQUAL(L"Test String", wideString);
}

UTEST(TestWideString2StringConversion)
{
    // Given:
    const std::wstring cTestString = L"Test String";

    // When:
    const std::string string = CxxUtils::ws2s(cTestString);

    // Then:
    UTEST_ASSERT_EQUAL("Test String", string);
}

UTEST(TestUtf8String2WideStringConversion)
{
    // Given:
    const std::string cTestString = "UTF-8 строка с кирилией";

    // When:
    const std::wstring wideString = CxxUtils::s2ws(cTestString);

    // Then:
    UTEST_ASSERT_EQUAL(L"UTF-8 строка с кирилией", wideString);
}

UTEST(TestUtf8StringLength)
{
    // Given:
    const std::string cTestString = "UTF-8 строка с кирилией";

    // When:
    const auto length = CxxUtils::utf8length(cTestString);

    // Then:
    UTEST_ASSERT_EQUAL(std::wstring(L"UTF-8 строка с кирилией").size(), length);
}
