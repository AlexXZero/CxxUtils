/*
 * @file json5e.h
 * @brief JSON5e - Enhanced JSON format parser with extended features
 *
 * JSON5e extends JSON and JSON5 with additional features for improved
 * developer experience and configuration management. It maintains full
 * compatibility with JSON while adding powerful new capabilities.
 *
 * Key Features:
 * - Comments: Single-line (//) and multi-line (/ * * /) comments
 * - Multiline Strings: Line continuation (\) and raw newlines within quoted strings
 * - Trailing Commas: Allowed in objects and arrays
 * - Unquoted Identifiers: Both keys and simple values can be unquoted,
 *   (cannot contain syntax characters: []:,'"\\$@{}). Whitespace preserved.
 * - Flexible Quotes: Both single (') and double (") string quotes and triple quotation for text
 * - Enhanced Numbers: Hex (0x), binary (0b), underscore separators (1_000), explicit plus (+)
 * - Import Directive: @import "path" for including external files (paths relative to current file)
 * - Environment Variables: ${VAR:-default} syntax with JSON5e value as fallback (default values are not supported yet)
 * - String Concatenation: Adjacent strings are automatically joined
 *
 * Parsing Rules:
 * - Unquoted strings preserve internal whitespace (e.g., `15% +10px` is one string)
 * - JSON keywords (true, false, null) require quotes when used as literal strings
 * - Numbers with prefixes (0x, 0b) require contiguous hex/digits (space makes them strings)
 * - Values containing ':' must be quoted
 * - Variables are expanded before string concatenation
 * - @import directives are processed recursively (circular imports detected)
 *
 * Example:
 * // Application configuration
 * {
 *     name: 'my-app',
 *     version: ${APP_VERSION:-"dev"},
 *     port: 0x1F90, // 8080 in hex
 *     features: [
 *         'comments',
 *         'trailing commas',
 *         'unquoted keys', // trailing comma OK!
 *     ],
 *     delta: +10,
 *     status: active,                    // Unquoted string value
 *     debug: true,                       // Boolean (still special)
 *     count: 42,                         // Number
 *     width: 15% +10px,                  // String with internal spaces
 *     css: margin: 10px 15px 10px 5px,   // Multiple spaces
 *     filter: brightness(150%) blur(2px), // Complex string value
 *     strings: {
 *         continued: "this is a \
 * multi-line string",
 *         literal: "this is a
 * multi-line string",
 *     },
 *     text: """
 *       This text can "use" quotes 'inside'
 *     """,
 *     elements: [
 *         @import "form.json",                   // Relative to current file
 *         @import "/absolute/path.json",         // Absolute path
 *     ],
 *     database: {
 *         host: ${DB_HOST:-"localhost"},
 *         port: ${DB_PORT:-5432}                 // Number default
 *     },
 *     message1: "This string " "is automatically " "concatenated"
 *     message2: "Hello " ${USER:-"World"} "!",    // Concatenation: "Hello World!"
 *
 *     // Unquoted values with special chars must be quoted
 *     escaped1: "value with: colon",         // Contains ':'
 *     escaped2: "${not_a_var}",              // Quoted ${} is literal
 *     alsoEscaped: 'value with [brackets]',  // Contains '[' or ']'
 *     needsQuotes: "value with {braces}"     // Contains '{' or '}'
 * }
 */

#ifndef CXX_UTILS_JSON5E_H
#define CXX_UTILS_JSON5E_H

#include "json5e/json_parser.h"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <string_view>
#include <string>
#include <type_traits>
#include <iterator>

namespace CxxUtils::json5e {
namespace detail {

/**
 * @brief Read entire std::istream into string
 */
inline std::string readStream(std::istream& in)
{
    return std::string(
        std::istreambuf_iterator<char>(in),
        std::istreambuf_iterator<char>()
    );
}

/**
 * @brief Read entire FILE* into string
 */
inline std::string readFile(FILE* file)
{
    std::string result;
    char buffer[4096];

    while (true) {
        const size_t read = std::fread(buffer, 1, sizeof(buffer), file);
        if (read > 0) {
            result.append(buffer, read);
        }
        if (read < sizeof(buffer)) {
            if (std::ferror(file)) {
                throw std::runtime_error("FILE* read error");
            }
            break;
        }
    }

    return result;
}

/**
 * @brief Convert input into either string_view (preferred) or string (fallback)
 */
template<typename Input>
auto toBuffer(Input&& input)
{
    using T = std::decay_t<Input>;

    // ---- Zero-copy cases ----
    if constexpr (std::is_same_v<T, std::string_view>) {
        return input;
    }
    else if constexpr (std::is_same_v<T, const char*> ||
                       std::is_same_v<T, char*>) {
        if constexpr (std::is_pointer_v<std::remove_reference_t<Input>>) {
            if (!input) {
                throw std::invalid_argument("null pointer input");
            }
        }
        return std::string_view(input);
    }
    else if constexpr (std::is_same_v<T, std::string>) {
        return std::string_view(input);
    }

    // ---- Filename ----
    else if constexpr (std::is_same_v<T, std::filesystem::path>) {
        std::ifstream stream(input, std::ios::binary);
        if (!stream) {
            throw std::runtime_error("Failed to open file: " + input.string());
        }
        return readStream(stream); // owning
    }

    // ---- Stream ----
    else if constexpr (std::is_base_of_v<std::istream, std::remove_reference_t<T>>) {
        return readStream(input); // owning
    }

    // ---- FILE* ----
    else if constexpr (std::is_same_v<T, FILE*>) {
        if (!input) {
            throw std::invalid_argument("null FILE* input");
        }
        return readFile(input); // owning
    }

    // ---- Generic container ----
    else {
        using std::begin;
        using std::end;
        return std::string(begin(input), end(input)); // owning
    }
}

} // namespace detail

/**
 * @brief Parse from generic input
 *
 * @tparam InputType - A compatible input, for instance:
 *  - an std::istream object
 *  - a FILE pointer (throws if null)
 *  - a C-style array of characters
 *  - a pointer to a null-terminated string of single byte characters (throws if null)
 *  - a std::string
 *  - a std::filesystem::path (opens and reads from the file at the given path, throws on failure)
 *  - an object obj for which begin(obj) and end(obj) produces a valid pair of iterators.
 *
 * @param [in] input - Input to parse from.
 *
 * @param [in] sourcePath Logical source path associated with the input.
 * Used for resolving relative imports and for error reporting.
 *
 * @param [in] allowExceptions If true, parsing errors are reported via exceptions.
 * Otherwise, a discarded (empty) JSON value is returned on failure.
 */
template<typename InputType, typename Dialect = Json5eDialect>
nlohmann::json parse(InputType&& input,
                     const std::filesystem::path& sourcePath = {},
                     bool allowExceptions = true)
{
    try {
        if constexpr (std::is_same_v<std::decay_t<InputType>, std::filesystem::path>) {
            std::filesystem::path source = sourcePath.empty()? input : sourcePath;
            auto buffer = detail::toBuffer(std::forward<InputType>(input));
            JsonParser<Dialect> parser(std::string_view(buffer), source);
            return parser.template parseDocument<nlohmann::json>();
        } else {
            auto buffer = detail::toBuffer(std::forward<InputType>(input));
            JsonParser<Dialect> parser(std::string_view(buffer), sourcePath);
            return parser.template parseDocument<nlohmann::json>();
        }
    } catch (...) {
        if (allowExceptions) {
            throw; // Re-throw the original parse error
        }
        return {}; // Return discarded JSON
    }
}

/**
 * @brief Parse from iterator pair
 *
 * @tparam IteratorType - a compatible iterator type, for instance:
 *  - a pair of std::string::iterator or std::vector<std::uint8_t>::iterator
 *  - a pair of pointers such as ptr and ptr + len
 *
 * @param [in] first - iterator to the start of a character range
 * @param [in] last  - iterator to the end of a character range
 *
 * @param [in] sourcePath Logical source path associated with the input.
 * Used for resolving relative imports and for error reporting.
 *
 * @param [in] allowExceptions If true, parsing errors are reported via exceptions.
 * Otherwise, a discarded (empty) JSON value is returned on failure.
 */
template<typename IteratorType, typename Dialect = Json5eDialect>
nlohmann::json parse(IteratorType first, IteratorType last,
                     const std::filesystem::path& sourcePath = {},
                     bool allowExceptions = true)
{
    using Category = typename std::iterator_traits<IteratorType>::iterator_category;
    static_assert(std::is_base_of_v<std::random_access_iterator_tag, Category>,
                  "Iterator must point to contiguous char storage");

    const auto size = static_cast<size_t>(std::distance(first, last));
    const char* data = size > 0 ? std::addressof(*first) : nullptr;
    std::string_view view(data, size);
    return parse<std::string_view, Dialect>(std::move(view), sourcePath, allowExceptions);
}

} // namespace CxxUtils::json5e

#endif // CXX_UTILS_JSON5E_H
