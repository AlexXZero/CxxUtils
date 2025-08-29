#ifndef CXX_UTILS_UNICODE_H
#define CXX_UTILS_UNICODE_H

/**
 * @brief Temporarily disable deprecation warnings around std::wstring_convert.
 *
 * In C++17 and later, the header <codecvt> and std::wstring_convert were
 * officially deprecated. However, there is no direct standard replacement until
 * C++20+, and writing a complete UTF-8 codec by hand or pulling in ICU/Boost
 * is overkill for this library.
 *
 * To keep CxxUtils self-contained, we continue using std::wstring_convert and
 * explicitly suppress its deprecation warnings.
 *
 * When a reliable, lightweight, non-deprecated alternative is available in the
 * standard library, these macros and warning suppressions should be removed.
 */
#if defined(__GNUC__) && !defined(__clang__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(__clang__)
#  pragma clang diagnostic push
#  pragma clang diagnostic ignored "-Wdeprecated-declarations"
#endif

#include <string>   // for std::string
#include <codecvt>  // for std::codecvt_utf8
#include <locale>   // for std::wstring_convert

namespace CxxUtils {

// from https://stackoverflow.com/questions/4804298/how-to-convert-wstring-into-string
static inline std::wstring s2ws(const std::string& str)
{
    using convert_typeX = std::codecvt_utf8<wchar_t>;
    static std::wstring_convert<convert_typeX, wchar_t> converterX;

    return converterX.from_bytes(str);
}

static inline std::string ws2s(const std::wstring& wstr)
{
    using convert_typeX = std::codecvt_utf8<wchar_t>;
    static std::wstring_convert<convert_typeX, wchar_t> converterX;

    return converterX.to_bytes(wstr);
}

// from https://stackoverflow.com/questions/4063146/getting-the-actual-length-of-a-utf-8-encoded-stdstring
static constexpr inline std::size_t utf8length(std::string_view str) noexcept
{
    std::size_t count = 0;
    for (const auto c : str) if ((c & 0xc0) != 0x80) ++count; // not a continuation byte
    return count;
}

}

#if defined(__GNUC__) || defined(__clang__)
#  pragma GCC diagnostic pop
#endif

#endif // CXX_UTILS_UNICODE_H
