#include "UTest.hpp"
#include <CxxUtils/numeric_parser.h>

namespace Test {

template<typename T>
constexpr bool testParseNumeric(std::string_view sv, T expected, std::optional<size_t> n = std::nullopt) {
    T value = 0;
    auto result = CxxUtils::parseNumeric(sv, value);
    return (result.ptr == sv.data() + n.value_or(sv.length()))
        && (result.ec == std::errc{}) // no error
        && (value == expected);
}

template<typename T>
constexpr bool testParseNumericF(std::string_view sv, T expected, std::optional<size_t> n = std::nullopt) {
    static_assert(std::is_floating_point_v<T>);
    T value = 0;
    auto result = CxxUtils::parseNumeric(sv, value);
    return (result.ptr == sv.data() + n.value_or(sv.length()))
        && (result.ec == std::errc{}) // no error
        && (value > expected - 0.0000001 && value < expected + 0.0000001);
}

template<typename T = long double>
constexpr bool testParseNumericError(std::string_view sv, std::errc ec, size_t n) {
    T value = std::numeric_limits<T>::min() + 42;
    auto result = CxxUtils::parseNumeric(sv, value);
    return (result.ptr == sv.data() + n)
        && (result.ec == ec)
        && (value == std::numeric_limits<T>::min() + 42); // not changed
}

// integers
static_assert(testParseNumeric("123", 123));        // decimal number
static_assert(testParseNumeric("0x123", 0x123));    // hex number
static_assert(testParseNumeric("0xb101", 0xb101));  // hex number
static_assert(testParseNumeric("0123", 0123));      // oct number
static_assert(testParseNumeric("0b101", 0b101));    // bin number
static_assert(testParseNumeric("-123", -123));      // negative decimal
static_assert(testParseNumeric("-0x1101", -0x1101));// negative hex
static_assert(testParseNumeric("-01101", -01101));  // negative oct
static_assert(testParseNumeric("-0b1101", -0b1101));// negative bin
static_assert(testParseNumeric("+123", +123));      // explicit plus
static_assert(testParseNumeric("1'2'3", 1'2'3));    // ' as separator
static_assert(testParseNumeric("1_2_3", 123));      // _ as separator
static_assert(testParseNumeric("  123", 123));      // leading spaces
static_assert(testParseNumeric(" 123px", 123, 4u)); // with extra suffix at pos 4 which wasn't parsed
static_assert(testParseNumeric("  +0_1_2'3 px", 0123, 10u)); // complex example
static_assert(testParseNumericError<int8_t>("abc", std::errc::invalid_argument, 0u));
static_assert(testParseNumericError<unsigned>("-123", std::errc::invalid_argument, 0u));
static_assert(testParseNumericError<int8_t>("128", std::errc::result_out_of_range, 2u));
static_assert(testParseNumeric("-128", int8_t{-128})); // edge negative number
static_assert(testParseNumeric("255", uint8_t{255})); // edge positive number
static_assert(testParseNumericError<int8_t>("-129", std::errc::result_out_of_range, 3u));
static_assert(testParseNumericError<uint16_t>("100000", std::errc::result_out_of_range, 5u));

// floating
static_assert(testParseNumeric("123.456", 123.456));
static_assert(testParseNumeric(".123", .123));
static_assert(testParseNumeric("123.", 123.));
static_assert(testParseNumeric("1e10", 1e10));
static_assert(testParseNumeric("1.5e-3", 1.5e-3));
static_assert(testParseNumeric("1_000.25", 1'000.25));
static_assert(testParseNumeric("-inf", -std::numeric_limits<float>::infinity()));

// Valid decimal
static_assert(testParseNumeric("0", 0));
static_assert(testParseNumeric("123", 123));
static_assert(testParseNumeric("+123", +123));
static_assert(testParseNumeric("-123", -123));
static_assert(testParseNumeric("1.0", 1.0));
static_assert(testParseNumeric("0.5", 0.5));
static_assert(testParseNumeric(".5", .5));
static_assert(testParseNumeric("5.", 5.));
static_assert(testParseNumeric("+.5", +.5));
static_assert(testParseNumeric("-.5", -.5));
static_assert(testParseNumeric("1e10", 1e10));
static_assert(testParseNumeric("1e+10", 1e+10));
static_assert(testParseNumericF("1e-10", 1e-10));
static_assert(testParseNumeric("1.5e10", 1.5e10));
static_assert(testParseNumericF("1.5e-10", 1.5e-10));
static_assert(testParseNumeric("-1.5e+10", -1.5e+10));

// Invalid decimal
static_assert(testParseNumericError("", std::errc::invalid_argument, 0u));
static_assert(testParseNumericError("+", std::errc::invalid_argument, 1u));
static_assert(testParseNumericError("-", std::errc::invalid_argument, 1u));
static_assert(testParseNumericError(".", std::errc::invalid_argument, 0u));
static_assert(testParseNumericError("+.", std::errc::invalid_argument, 1u));
static_assert(testParseNumericError("-.", std::errc::invalid_argument, 1u));
static_assert(testParseNumericError("e10", std::errc::invalid_argument, 0u));
static_assert(testParseNumericError("1e", std::errc::invalid_argument, 2u));
static_assert(testParseNumericError("1e+", std::errc::invalid_argument, 3u));
static_assert(testParseNumericError("1e-", std::errc::invalid_argument, 3u));
static_assert(testParseNumeric("1.2.3", 1.2, 3u)); // only 1.2 is recognized as a numeric
static_assert(testParseNumeric("1..2", 1., 2u)); // TODO: review if that is an expected behavior (1. is recognized ad numeric)
static_assert(testParseNumericError("--1", std::errc::invalid_argument, 1u));
static_assert(testParseNumericError("++1", std::errc::invalid_argument, 1u));
static_assert(testParseNumericError("+-1", std::errc::invalid_argument, 1u));
static_assert(testParseNumeric("1e1.2", 1e1, 3u)); // only 1e1 is recognized as a numeric
static_assert(testParseNumeric("1e1e1", 1e1, 3u)); // only 1e1 is recognized as a numeric

// Valid hex
static_assert(testParseNumeric("0x1", 0x1));
static_assert(testParseNumeric("0X1", 0X1));
static_assert(testParseNumeric("0xDEADBEEF", 0xDEADBEEF));
static_assert(testParseNumeric("0xdeadbeef", 0xdeadbeef));
static_assert(testParseNumeric("0xDEAD_beef", 0xDEAD'beef));
static_assert(testParseNumeric("+0x1", +0x1));
static_assert(testParseNumeric("-0xABC", -0xABC));
static_assert(testParseNumeric("0x1_2_3", 0x1'2'3));

// Invalid hex
static_assert(testParseNumericError<int>("0x", std::errc::invalid_argument, 2u));
static_assert(testParseNumericError<int>("0x_", std::errc::invalid_argument, 2u));
static_assert(testParseNumericError<int>("0xG", std::errc::invalid_argument, 2u));
static_assert(testParseNumeric("0x1.2", 0x1, 3u)); // only 0x1 is recognized as a numeric
static_assert(testParseNumeric("0x1e-10", 0x1e, 4u)); // only 0x1e is recognized as a numeric, exponent not allowed
static_assert(testParseNumericError<int>("0x-1", std::errc::invalid_argument, 2u));
static_assert(testParseNumericError<int>("0x+1", std::errc::invalid_argument, 2u));
static_assert(testParseNumeric("_0x1", 0, 2u)); // only _0 is recognized as a numeric, underscore is not allowed at 0x prefix
static_assert(testParseNumericError<int>("0_x1", std::errc::invalid_argument, 1u)); // underscore is not allowed at 0x prefix, invalid octal number

// Valid binary
static_assert(testParseNumeric("0b0", 0b0));
static_assert(testParseNumeric("0b1", 0b1));
static_assert(testParseNumeric("0B1010", 0B1010));
static_assert(testParseNumeric("0b1010_0101", 0b1010'0101));
static_assert(testParseNumeric("+0b1", +0b1));
static_assert(testParseNumeric("-0b101", -0b101));

constexpr bool testParseNonNumeric(std::string_view sv) {
    long double value = 0;
    auto result = CxxUtils::parseNumeric(sv, value);
    return (result.ptr != sv.data() + sv.length());
}

// Invalid binary
static_assert(testParseNonNumeric("0b"));
static_assert(testParseNonNumeric("0b2"));
static_assert(testParseNonNumeric("0b102"));
static_assert(testParseNonNumeric("0b1.0"));
static_assert(testParseNonNumeric("0b1e10"));
static_assert(testParseNonNumeric("0b_"));
static_assert(testParseNonNumeric("_0b1"));
static_assert(testParseNonNumeric("0_b1"));

// Edge cases
static_assert(testParseNumeric("1.", 1.));
static_assert(testParseNumeric(".1", .1));
static_assert(testParseNonNumeric("."));
static_assert(testParseNonNumeric(".."));
static_assert(testParseNonNumeric("1.."));
static_assert(testParseNumeric("1e0", 1e0));
static_assert(testParseNumeric("1e+0", 1e+0));
static_assert(testParseNumeric("1e-0", 1e-0));
static_assert(testParseNumeric("1e01", 1e01));
static_assert(testParseNumeric("01", 01));
static_assert(testParseNumeric("00.1", 00.1));
static_assert(testParseNumeric("-0", -0));
static_assert(testParseNumeric("+0", +0));
static_assert(testParseNumeric("-0.0", -0.0));
static_assert(testParseNonNumeric("-."));
static_assert(testParseNonNumeric("+.e1"));
static_assert(testParseNumeric("1_e1", 1e1));
static_assert(testParseNumeric("0x1_", 0x1));
static_assert(testParseNumeric("0b1_", 0b1));

} // namespace Test
