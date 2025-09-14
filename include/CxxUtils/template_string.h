/**
 * @file template_string.h
 * @brief Utilities for representing string literals as template parameters.
 *
 * This header provides a mechanism to convert string literals (`const char[]`)
 * into a type-level representation (`TemplateStringLiteral<char...>`).
 * Such types can then be used as template parameters, enabling compile-time
 * association of string identifiers with classes, CRTP bases, or other templates.
 *
 * Contents:
 * - TemplateStringLiteral: encodes a string literal as a type
 * - IsTemplateStringLiteral: trait to detect TemplateStringLiteral types
 *
 * Typical use cases:
 * - Attaching string identifiers to CRTP base classes
 * - Creating strongly-typed compile-time tags from string literals
 * - Generating keys for localization or reflection systems
 * - Avoiding runtime string overhead when only type-level binding is required
 */
#ifndef CXX_UTILS_TEMPLATE_STRING_H
#define CXX_UTILS_TEMPLATE_STRING_H

#include <type_traits>

namespace CxxUtils {

/**
 * @brief Represents a string literal as a type usable in template parameters.
 *
 * This utility makes it possible to embed string literals into templates by
 * converting them into a type-level representation (`char...`).
 *
 * @tparam Chars Sequence of characters forming the string literal.
 *
 * @note This is not intended as a general-purpose compile-time string class.
 *       Its only purpose is to provide a bridge for passing string literals
 *       as template arguments, with their content accessible at compile time.
 *
 * @code
 * // Example: defining a user-defined literal
 * template <typename T, T... Chars>
 * constexpr CxxUtils::TemplateStringLiteral<Chars...> operator""_my_tag() noexcept { return {}; }
 *
 * // Using it in a CRTP class
 * template<typename Str> class BaseCRTP {
 * public:
 *     static constexpr std::string_view getString() noexcept { return Str::value; }
 * };
 *
 * using MyType = BaseCRTP<decltype("MyString"_my_tag)>;
 * @endcode
 */
template <char... Chars>
struct TemplateStringLiteral {
    static constexpr char value[sizeof...(Chars) + 1] = {Chars..., '\0'};
};

/**
 * @brief Convenience variable template for checking if a type is TemplateStringLiteral.
 *
 * Evaluates to `true` if `T` is a TemplateStringLiteral<...>, otherwise `false`.
 *
 * @code
 * static_assert(CxxUtils::IsTemplateStringLiteral<TemplateStringLiteral<'A','B'>>); // true
 * static_assert(!CxxUtils::IsTemplateStringLiteral<int>);                           // false
 * @endcode
 */
template<typename T>
struct IsTemplateStringLiteral_ : std::false_type {};
template<char... Chars>
struct IsTemplateStringLiteral_<TemplateStringLiteral<Chars...>> : std::true_type {};
template<typename T>
inline constexpr bool IsTemplateStringLiteral = IsTemplateStringLiteral_<T>::value;

} // namespace CxxUtils

#endif // CXX_UTILS_TEMPLATE_STRING_H
