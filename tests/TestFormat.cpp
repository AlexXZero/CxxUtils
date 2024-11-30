#include "UTest.hpp"
#include <CxxUtils/format.h>

UTEST(TestFormatEmptyString)
{
    // Given:
    constexpr auto expected = "";

    // When:
    CxxUtils::Format format("");

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatNoPlaceholders)
{
    // Given:
    constexpr auto expected = "Static text";

    // When:
    CxxUtils::Format format("Static text");

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormat)
{
    // Given:
    constexpr auto expected = "Hello world! 12345";

    // When:
    CxxUtils::Format format("Hello %s %u%d", "world!", 123, 45);

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatAppend)
{
    // Given:
    constexpr auto expected = "Hello world! 12345 Goodbye";

    // When:
    CxxUtils::Format format("Hello %s %u%d", "world!", 123, 45);
    format.append(" Goodbye");

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatBitwiseLeftOperator)
{
    // Given:
    constexpr auto expected = "Value: 42; Debug: Ok";

    // When:
    CxxUtils::Format format("Value: %d;", 42);
    format << " Debug: " << "Ok";

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatInteger)
{
    // Given:
    constexpr auto expected = "Value: 42";

    // When:
    CxxUtils::Format format("Value: %d", 42);

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatFloat)
{
    // Given:
    constexpr auto expected = "Pi: 3.14";

    // When:
    CxxUtils::Format format("Pi: %.2f", 3.14159);

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatHexadecimal)
{
    // Given:
    constexpr auto expected = "Hex: 2A";

    // When:
    CxxUtils::Format format("Hex: %X", 42);

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatCharacter)
{
    // Given:
    constexpr auto expected = "Letter: A";

    // When:
    CxxUtils::Format format("Letter: %c", 'A');

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatLongStrings)
{
    // Given:
    constexpr auto cInternalFormatBufferSize = 1024;
    std::string longString(cInternalFormatBufferSize, 'A'); // 1024 'A's
    constexpr auto expectedPrefix = "Prefix: ";
    std::string expected = expectedPrefix + longString;
    expected.resize(cInternalFormatBufferSize - 1); // 1 character used by Format as null-terminator

    // When:
    CxxUtils::Format format("Prefix: %s", longString.c_str());

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected.c_str(), format);
}

UTEST(TestFormatFinalize)
{
    // Given:
    constexpr auto expected = "Hello world!";

    // When:
    CxxUtils::Format format("Hello");
    format.finalize(" world!");

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}

UTEST(TestFormatFinalizeLongStrings)
{
    // Given:
    constexpr auto cInternalFormatBufferSize = 1024;
    std::string longString(cInternalFormatBufferSize, 'A'); // 1024 'A's
    constexpr auto expectedPrefix = "Prefix: ";
    std::string expected = expectedPrefix + longString;
    expected.resize(cInternalFormatBufferSize - 8 - 1); // 1 character used by Format as null-terminator
    expected += " world!\n";

    // When:
    CxxUtils::Format format("Prefix: %s", longString.c_str());
    format.finalize(" world!\n");

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected.c_str(), format);
}

UTEST(TestFormatStdString)
{
    // Given:
    constexpr auto cInternalFormatBufferSize = 1024;
    std::string longString(cInternalFormatBufferSize, 'A'); // 1024 'A's
    constexpr auto expectedPrefix = "Prefix: ";
    std::string expected = expectedPrefix + longString + " world!\n";

    // When:
    CxxUtils::Format<std::string> format("Prefix: %s", longString.c_str());
    format.finalize(" world!\n");

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected.c_str(), format);
}

UTEST(TestFormatStdStringFormat)
{
    // Given:
    constexpr auto expected = "Hello world! Hooray!";

    // When: use std::string as formatted string (1st argument)
    CxxUtils::Format<std::string> format("Hello %s!" + std::string(" Hooray!"), "world");

    // Then:
    UTEST_ASSERT_EQUAL_STRING(expected, format);
}
