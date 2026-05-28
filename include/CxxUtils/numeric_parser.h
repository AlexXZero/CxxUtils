/**
 * @file numeric_parser.h
 * @brief Policy-based numeric parsing utilities for C++17.
 *
 * This module provides a lightweight alternative to std::from_chars,
 * extended with configurable parsing behavior and support for std::string_view.
 *
 * Supported features:
 * - Parsing of integral and floating-point types
 * - Base autodetection for integers (decimal, hexadecimal, binary, octal)
 * - Optional sign handling (including configurable '+' support)
 * - Digit separators ('_' and '\'') similar to C++14
 * - Optional whitespace skipping
 * - Partial parsing with pointer-based result reporting
 *
 * The parsing behavior is controlled via Policy types, allowing fine-grained
 * customization without runtime overhead.
 *
 * Design goals:
 * - constexpr-friendly implementation (where possible in C++17)
 * - no dynamic memory allocation
 * - predictable and consistent error handling via std::errc
 * - zero-overhead abstractions through compile-time configuration
 *
 * The API follows the general philosophy of std::from_chars:
 * - parsing stops at the first invalid character
 * - no exceptions are thrown
 * - the output value is not modified on failure
 *
 * @warning The returned pointer in NumericParseResult refers to the original
 *          input range and must not outlive it.
 */
#ifndef CXX_UTILS_NUMERIC_PARSER_H
#define CXX_UTILS_NUMERIC_PARSER_H

#include <system_error> // std::errc
#include <string_view>
#include <optional>
#include <limits>
#include <cstdint>
#include <cassert>

namespace CxxUtils {

/**
 * @brief Result of numeric parsing operation.
 *
 * Mirrors std::from_chars_result semantics.
 *
 * @note
 * - `ec == std::errc{}` indicates successful parsing
 * - `ptr` points to the first unparsed character
 * - On failure, `ptr` indicates where parsing stopped
 *
 * @warning
 * The output value is not modified if parsing fails.
 */
struct NumericParseResult {
    std::errc ec;
    const char* ptr;

    constexpr explicit operator bool() const noexcept {
        return ec == std::errc{};
    }
};

namespace Details {
/**
 * @brief Check whether a character is treated as whitespace
 * Provides a constexpr-compatible alternative to std::isspace
 */
constexpr bool isSpace(char c) noexcept
{
    //return std::isspace(static_cast<unsigned char>(c)); - non constexpr!
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

/**
 * @brief Convert character to digit based on base.
 * @tparam base The numeric base (2-36). Default is 10.
 */
template<int base = 10>
constexpr int charToDigit(char c) noexcept
{
    static_assert(base >= 2 && base <= 36, "Base must be between 2 and 36");

    if constexpr (base <= 10) {
        if (c >= '0' && c <= '0' + base - 1) return c - '0';
    } else {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'a' + base - 11) return c - 'a' + 10;
        if (c >= 'A' && c <= 'A' + base - 11) return c - 'A' + 10;
    }
    return -1;
}

/**
 * @brief Parse optional sign character
 *
 * Recognizes '+' and '-' depending on Policy and target type
 *
 * @tparam T       Target type
 * @tparam Policy  Parsing policy
 *
 * @param begin         Input pointer
 * @param end           Input end
 * @param[out] negative Output flag indicating negative sign
 *
 * @return Pointer advanced past sign if present
 *
 * @note For unsigned types, '-' is considered invalid
 */
template<typename T, typename Policy>
[[nodiscard]] constexpr static NumericParseResult parseSign(const char* begin, const char* end, bool& negative) noexcept {
    const char* ptr = begin;
    if (ptr < end) {
        if constexpr (Policy::allowExplicitPlus) {
            if (*ptr == '+') {
                negative = false;
                return {std::errc{}, ++ptr};
            }
        }
        if constexpr (std::is_signed_v<T>) {
            if (*ptr == '-') {
                negative = true;
                return {std::errc{}, ++ptr};
            }
        }
    }

    negative = false;
    return {std::errc{}, ptr};
}

/**
 * @brief Detect numeric base from optional prefix according to Policy
 *
 * Recognizes standard integer prefixes:
 * - "0x" / "0X" for hexadecimal
 * - "0b" / "0B" for binary
 * - leading '0' for octal
 *
 * The detection is controlled by Policy flags and only applied when
 * compatible with the configured base
 *
 * @tparam Policy Parsing policy defining allowed prefixes and base behavior
 *
 * @param begin Pointer to the current parsing position
 * @param end   Pointer to one-past-the-end of the input range
 * @param base  [in/out] Base value. May be updated if a valid prefix is found
 *
 * @return NumericParseResult with:
 *         - ec  : always std::errc{} (no failure conditions)
 *         - ptr : pointer advanced past the detected prefix, or unchanged if none
 *
 * @note If Policy::base is 0, the default base is treated as decimal unless
 *       a valid prefix overrides it.
 *
 * @warning This function does not validate that digits follow the prefix
 *          That responsibility belongs to the digit parsing stage
 */
template<typename Policy>
[[nodiscard]] constexpr static NumericParseResult parseBase(const char* begin, const char* end, int& base) noexcept {
    const char* ptr = begin;

    if constexpr (Policy::base == 0 || Policy::base == 2 ||
                  Policy::base == 8 || Policy::base == 16) {
        const char* prefixPtr = ptr + 1;
        base = Policy::base;
        if (prefixPtr < end && *ptr == '0') {
            if constexpr (Policy::allowHexPrefix && (Policy::base == 0 || Policy::base == 16)) {
                if (*prefixPtr == 'x' || *prefixPtr == 'X') {
                    base = 16;
                    ptr += 2;
                }
            }
            if constexpr (Policy::allowBinPrefix && (Policy::base == 0 || Policy::base == 2)) {
                if (*prefixPtr == 'b' || *prefixPtr == 'B') {
                    base = 2;
                    ptr += 2;
                }
            }
            if constexpr (Policy::allowOctPrefix && (Policy::base == 0 || Policy::base == 8)) {
                if (base == Policy::base) {
                    base = 8;
                    ptr += 1;
                }
            }
        }
        if (base == 0) {
            base = 10;
        }
    }

    return {std::errc{}, ptr};
}

/**
 * @brief Parse a sequence of digits for a fixed base
 *
 * Accumulates the result while checking for overflow
 *
 * @tparam T                    Unsigned accumulation type
 * @tparam base                 Numeric base (2..36)
 * @tparam allowDigitSeparator  Enables '_' and '\'' as ignored separators
 *
 * @param begin Start of digit sequence
 * @param end   End of input
 * @param[out] value Parsed result
 *
 * @return NumericParseResult pointing to the first non-digit character
 *         or to the position where overflow occurred
 *
 * @note At least one valid digit must be present
 * @warning Does not handle sign or prefixes (suitable for unsigned numbers)
 */
template<typename T, int base, bool allowDigitSeparator>
[[nodiscard]] constexpr static NumericParseResult parseDigits(const char* begin, const char* end, T& value) noexcept {
    const char* ptr = begin;
    bool hasDigit = false;
    const T maxDiv = std::numeric_limits<T>::max() / static_cast<T>(base);
    const T maxMod = std::numeric_limits<T>::max() % static_cast<T>(base);
    for (value = 0; ptr < end; ++ptr) {
        char c = *ptr;
        if constexpr (allowDigitSeparator) {
            if (c == '_' || c == '\'')
                continue;
        }

        int digit = charToDigit<base>(c);
        if (digit < 0) break;

        hasDigit = true;

        // Overflow check
        if (value > maxDiv || (value == maxDiv && static_cast<T>(digit) > maxMod))
        {
            return {std::errc::result_out_of_range, ptr};
        }
        value = static_cast<T>(value * base + digit);
    }
    if (!hasDigit) return {std::errc::invalid_argument, begin};

    return {std::errc{}, ptr};
}

template<typename T>
constexpr T pow(T base, int exp) noexcept
{
    T result = static_cast<T>(1);

    if (exp > 0) {
        for (int i = 0; i < exp; ++i)
            result *= base;
    } else if (exp < 0) {
        for (int i = 0; i < -exp; ++i)
            result /= base;
    }

    return result;
}

constexpr char toLowerAscii(char c) noexcept
{
    return (c >= 'A' && c <= 'Z') ? (c + ('a' - 'A')) : c;
}

constexpr bool equalsIgnoreCase(const char* ptr, const char* end, const char* lowerStr) noexcept
{
    const char* s = lowerStr;

    while (ptr < end && *s) {
        if (toLowerAscii(*ptr) != *s)
            return false;
        ++ptr;
        ++s;
    }

    return (ptr == end) && (*s == '\0');
}
} // namespace Details

struct BaseNumericPolicy {
    static constexpr bool allowExplicitPlus = true;
    static constexpr bool ignoreLeadingSpaces = true;
    static constexpr bool allowDigitSeparator = true; // allow to use underscore as digit separator (like C++14)
};

struct IntegerPolicy : BaseNumericPolicy {
    static constexpr int base = 0; // 0 - means auto or 2 to 36 are allowed for manual setup
    static constexpr bool allowHexPrefix = true;    // use 0x as hex prefix (used only if base equal 0 or 16, otherwise ignored)
    static constexpr bool allowBinPrefix = true;    // use 0b as bin prefix (used only if base equal 0 or 2, otherwise ignored)
    static constexpr bool allowOctPrefix = true;    // use 0 as octal prefix (used only if base equal 0 or 8, otherwise ignored)
    static constexpr bool allowHexSuffix = true;    // use h as hex suffix  (used only if base equal 0 or 16, otherwise ignored)
};

struct FloatingPolicy : BaseNumericPolicy {
    static constexpr bool allowImplicitFraction = true; // allow leading or trailing dots (.123 and 123.)
    static constexpr bool allowExponentForm = true;
    static constexpr bool allowIEEE754 = true;      // positive infinity, negative infinity, and NaN
};

/**
 * @brief Parse an integer value from a character range according to a policy
 *
 * Provides a constexpr-friendly alternative to std::from_chars, extended with:
 * - Optional explicit '+' sign
 * - Optional base autodetection:
 *   - "0x"/"0X" for hexadecimal
 *   - "0b"/"0B" for binary
 *   - "0" prefix for octal
 * - Optional digit separators ('_' and '\'')
 * - Optional leading whitespace skipping
 *
 * Parsing stops at the first invalid character. No exceptions are thrown
 *
 * @tparam T        Target integer type
 * @tparam Policy   Parsing rules (base, prefixes, separators, etc.)
 *
 * @param begin     Pointer to the beginning of the input range
 * @param end       Pointer to the end of the input range
 * @param[out] value Output parsed value (unchanged on error)
 *
 * @return NumericParseResult containing:
 *         - ec  : std::errc{} on success, error code otherwise
 *         - ptr : pointer to the first unparsed character
 *
 * @note On overflow, parsing stops and std::errc::result_out_of_range is returned
 * @note Invalid input results in std::errc::invalid_argument
 *
 * @warning Digit separators are ignored but not validated for correct placement
 *          (e.g. consecutive separators may be accepted depending on Policy)
 */
template<typename T, typename Policy = IntegerPolicy, std::enable_if_t<std::is_integral_v<T>, int> = 0>
[[nodiscard]] constexpr static NumericParseResult parseInteger(const char* begin, const char* end, T& value) noexcept {
    using UnsignedT = std::make_unsigned_t<T>;

    static_assert(
        Policy::base == 0 || (Policy::base >= 2 && Policy::base <= 36),
        "Invalid base selected"
    );

    const char* ptr = begin;

    // ---- Leading spaces ----
    if constexpr (Policy::ignoreLeadingSpaces) {
        while (ptr < end && Details::isSpace(*ptr))
            ++ptr;
    }

    // ---- Sign ----
    bool negative = false;
    if (auto result = Details::parseSign<T, Policy>(ptr, end, negative)) {
        ptr = result.ptr;
    } else {
        return result;
    }

    // --- Base detection ---
    auto base = Policy::base;
    if (auto result = Details::parseBase<Policy>(ptr, end, base)) {
        ptr = result.ptr;
    } else {
        return result;
    }

    // ---- Main parse ----
    UnsignedT accum = 0;
    NumericParseResult result{};
    if constexpr (Policy::base == 0) { // runtime dispatch base
        switch (base) {
        case 10: result = Details::parseDigits<UnsignedT, 10, Policy::allowDigitSeparator>(ptr, end, accum); break;
        case 0x10: result = Details::parseDigits<UnsignedT, 0x10, Policy::allowDigitSeparator>(ptr, end, accum); break;
        case 0b10: result = Details::parseDigits<UnsignedT, 0b10, Policy::allowDigitSeparator>(ptr, end, accum); break;
        case 010: result = Details::parseDigits<UnsignedT, 010, Policy::allowDigitSeparator>(ptr, end, accum); break;
        default: result = {std::errc::not_supported, ptr}; // impossible case :)
        }
    } else {
        result = Details::parseDigits<UnsignedT, Policy::base, Policy::allowDigitSeparator>(ptr, end, accum);
    }
    if (result) {
        ptr = result.ptr;
    } else {
        return result;
    }

    // ---- Apply sign ----
    if constexpr (std::is_signed_v<T>) {
        if (negative) {
            if (accum > static_cast<UnsignedT>(std::numeric_limits<T>::max()) + 1) {
                return {std::errc::result_out_of_range, ptr - 1};
            }
            value = -accum;
        } else {
            if (accum > static_cast<UnsignedT>(std::numeric_limits<T>::max())) {
                return {std::errc::result_out_of_range, ptr - 1};
            }
            value = accum;
        }
    } else {
        assert(!negative); // parseSign should catch it earlier, so impossible case
        value = accum;
    }

    return {std::errc{}, ptr};
}

/**
 * @brief Parse a floating-point value from a character range according to a policy.
 *
 * Intended to provide functionality similar to std::from_chars for floating-point
 * types, extended with configurable behavior:
 * - Optional leading or trailing decimal point (e.g. ".123", "123.")
 * - Optional exponent form (e.g. "1.23e+10")
 * - Optional digit separators
 * - Optional recognition of IEEE-754 special values ("inf", "nan")
 *
 * @tparam T        Target floating-point type
 * @tparam Policy   Parsing rules controlling accepted syntax
 *
 * @param begin     Pointer to the beginning of the input range
 * @param end       Pointer to one-past-the-end of the input range
 * @param value     Output parsed value (unchanged on failure)
 *
 * @return NumericParseResult containing:
 *         - ec  : std::errc{} on success, error code otherwise
 *         - ptr : pointer to the first unparsed character
 *
 * @note Parsing stops at the first invalid character
 *
 * @warning Exact rounding behavior and edge-case handling (e.g. subnormals)
 *          depend on the final implementation strategy
 */
template<typename T, typename Policy = FloatingPolicy, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
[[nodiscard]] constexpr static NumericParseResult parseFloating(const char* begin, const char* end, T& value) noexcept {
#if 0 // Not supported
    static_assert(
        Policy::base == 0 || (Policy::base >= 2 && Policy::base <= 36),
        "Invalid base selected"
    );
#endif
    const char* ptr = begin;

    // ---- Leading spaces ----
    if constexpr (Policy::ignoreLeadingSpaces) {
        while (ptr < end && Details::isSpace(*ptr))
            ++ptr;
    }

    // ---- Sign ----
    bool negative = false;
    if (auto result = Details::parseSign<T, Policy>(ptr, end, negative)) {
        ptr = result.ptr;
    } else {
        return result;
    }

    // ---- Special IEEE option ----
    if constexpr (Policy::allowIEEE754) {
        // Note: special values should take whole rest part of the string

        // --- infinity ---
        if (Details::equalsIgnoreCase(ptr, end, "inf")
                || Details::equalsIgnoreCase(ptr, end, "infinity")) {
            value = negative
                ? -std::numeric_limits<T>::infinity()
                :  std::numeric_limits<T>::infinity();
            return {std::errc{}, end};
        }

        // --- NaN ---
        if (Details::equalsIgnoreCase(ptr, end, "nan")) {
            // Note: ignore meaningless sign
            value = std::numeric_limits<T>::quiet_NaN();
            return {std::errc{}, end};
        }
    }

    // --- Base detection ---
#if 0 // Not supported
    auto base = Policy::base;
    if (auto result = Details::parseBase<Policy>(ptr, end, base)) {
        ptr = result.ptr;
    } else {
        return result;
    }
#else
    constexpr auto base = 10;
#endif
    if (base != 10) { // Other bases not supported for now
        return {std::errc::not_supported, ptr};
    }

    const char* numberStart = ptr;

    // ---- Integer part ----
    std::uintmax_t intPart = 0;
    bool hasInt = true;
    if constexpr (Policy::allowImplicitFraction) {
        if (ptr < end && *ptr == '.') {
            hasInt = false;
        }
    }
    if (hasInt) {
        if (auto result = Details::parseDigits<std::uintmax_t, base, Policy::allowDigitSeparator>(ptr, end, intPart)) {
            ptr = result.ptr;
        } else {
            return result;
        }
    }

    // ---- Fraction part ----
    std::uintmax_t fracPart = 0;
    int fracDigits = 0;
    if (ptr < end && *ptr == '.') {
        const std::uintmax_t maxDiv = std::numeric_limits<std::uintmax_t>::max() / static_cast<std::uintmax_t>(base);
        const std::uintmax_t maxMod = std::numeric_limits<std::uintmax_t>::max() % static_cast<std::uintmax_t>(base);
        for (++ptr; ptr < end; ++ptr) {
            char c = *ptr;
            if constexpr (Policy::allowDigitSeparator) {
                if (c == '_' || c == '\'')
                    continue;
            }

            int digit = Details::charToDigit<base>(c);
            if (digit < 0) break;

            // Overflow check
            if (fracPart > maxDiv || (fracPart == maxDiv && static_cast<std::uintmax_t>(digit) > maxMod))
            {
                // TODO: just ignore the rest frac part?
                return {std::errc::result_out_of_range, ptr};
            }
            ++fracDigits;
            fracPart = static_cast<std::uintmax_t>(fracPart * base + digit);
        }
    }

    if (!hasInt && fracDigits == 0) {
        return {std::errc::invalid_argument, numberStart};
    }

    // ---- Exponent ----
    int exp = 0;
    bool hasExp = false;
    if constexpr (Policy::allowExponentForm) {
        if (ptr < end && (*ptr == 'e' || *ptr == 'E')) {
            hasExp = true;
            ++ptr;

            // ---- Sign ----
            bool expNeg = false;
            if (auto result = Details::parseSign<int, Policy>(ptr, end, expNeg)) {
                ptr = result.ptr;
            } else {
                return result;
            }

            if (auto result = Details::parseDigits<int, base, Policy::allowDigitSeparator>(ptr, end, exp)) {
                ptr = result.ptr;
            } else {
                return result;
            }

            if (expNeg) {
                exp = -exp;
            }
        }
    }

    // ---- Combine ----
    T result = static_cast<T>(intPart);
    if (fracDigits > 0) {
        result += static_cast<T>(fracPart) / Details::pow<T>(base, fracDigits);
    }
    if (hasExp) {
        result *= Details::pow<T>(base, exp);
    }
    if (negative) {
        result = -result;
    }
    value = result;
    return {std::errc{}, ptr};
}

/**
 * @brief Parse a numeric value from a string_view using the default policy
 *
 * Dispatches to either integer or floating-point parser depending on T
 * The input is not required to be null-terminated
 *
 * @tparam T Target numeric type
 *
 * @param sv    Input string view
 * @param value Output parsed value (unchanged on failure)
 *
 * @return NumericParseResult containing:
 *         - ec  : std::errc{} on success, error code otherwise
 *         - ptr : pointer to the first unparsed character
 *
 * @note For integral types, IntegerPolicy is used
 * @note For floating-point types, FloatingPolicy is used
 *
 * @warning The returned pointer refers to the original string_view data
 *          It becomes invalid if the underlying data is destroyed
 */
template<typename T>
[[nodiscard]] constexpr static NumericParseResult parseNumeric(std::string_view sv, T& value) noexcept {
    if constexpr (std::is_integral_v<T>) {
        return parseInteger<T>(sv.data(), sv.data() + sv.size(), value);
    } else {
        return parseFloating<T>(sv.data(), sv.data() + sv.size(), value);
    }
}

/**
 * @brief Parse a numeric value from a string_view using a custom policy
 *
 * Dispatches to either integer or floating-point parser depending on T,
 * applying the specified Policy to control parsing behavior
 *
 * @tparam Policy Parsing rules (base, prefixes, separators, etc.)
 * @tparam T      Target numeric type
 *
 * @param sv    Input string view
 * @param value Output parsed value (unchanged on failure)
 *
 * @return NumericParseResult containing:
 *         - ec  : std::errc{} on success, error code otherwise
 *         - ptr : pointer to the first unparsed character
 *
 * @note The policy must be compatible with the target type category
 *       (integral or floating-point)
 */
template<typename Policy, typename T>
[[nodiscard]] constexpr static NumericParseResult parseNumeric(std::string_view sv, T& value) noexcept {
    if constexpr (std::is_integral_v<T>) {
        return parseInteger<T, Policy>(sv.data(), sv.data() + sv.size(), value);
    } else {
        return parseFloating<T, Policy>(sv.data(), sv.data() + sv.size(), value);
    }
}

} // namespace CxxUtils

#endif // CXX_UTILS_NUMERIC_PARSER_H
