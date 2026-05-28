#ifndef CXX_UTILS_JSON5E_SEMANTIC_PROCESSOR_H
#define CXX_UTILS_JSON5E_SEMANTIC_PROCESSOR_H

#include "common.h"
#include "tokenizer.h"
#include "../numeric_parser.h"
#include <variant>

namespace CxxUtils::json5e {

struct Json5eSemanticDialect : public Json5eTokenizerDialect {
    static constexpr bool treatUnknownLiteralsAsString = true;
    static constexpr bool allowHexIntegers = true;
    static constexpr bool allowBinaryIntegers = true;
    static constexpr bool allowLeadingPlusInNumbers = true;
    static constexpr bool allowStringConcatenation = true;
    static constexpr bool allowImportDirectives = true;
};

/**
 * @brief Strict RFC-compatible JSON semantic rules.
 *
 * Supports only standard JSON semantic:
 * - Double-quoted strings
 * - No comments
 * - No whitespace-preserving literals
 * - No extended delimiters
 */
struct StrictJsonSemanticDialect : public StrictJsonTokenizerDialect {
    static constexpr bool treatUnknownLiteralsAsString = false;
    static constexpr bool allowHexIntegers = false;
    static constexpr bool allowBinaryIntegers = false;
    static constexpr bool allowLeadingPlusInNumbers = false;
    static constexpr bool allowStringConcatenation = false;
    static constexpr bool allowImportDirectives = false;
    // Underscored integer support, etc
};

/**
 * @brief Semantic token produced by the processor.
 */
struct SemanticToken {
    enum class Kind {
        ObjectBegin,
        ObjectEnd,
        ArrayBegin,
        ArrayEnd,
        Colon,
        Comma,
        String,         ///< Quoted string (value is unquoted with resolved escape characters)
        Integer,        ///< Integer numeric value
        Floating,       ///< Floating numeric value
        Boolean,        ///< True or False boolean value
        Null,           ///< Null value
        Import,         ///< Import directive (value is unquoted path to imported file)
        EndOfFile,      ///< End of input stream
    };
    using Value = std::variant<
                                std::string,    ///< Unquoted string
                                intmax_t,       ///< Integer number
                                long double,    ///< Floating number
                                bool,           ///< Boolean value
                                std::nullptr_t  ///< Null value or non value
                            >;


    Kind kind;              ///< Token kind
    Value value;            ///< Parsed token value
    TokenPosition position; ///< Position to the begin of the token in the original content

    SemanticToken(Kind k, TokenPosition p = {}) : kind{k}, value{nullptr}, position{p} {}
    SemanticToken(Kind k, Value v, TokenPosition p = {}) : kind{k}, value{v}, position{p} {}
};

/**
 * @brief Semantic Token Processor: Transforms lexical tokens into meaningful tokens.
 *
 * This middle-layer parser processes raw lexical tokens to produce semantically
 * validated tokens with resolved values. It bridges the gap between raw syntax
 * and structured data by applying language-specific transformations and
 * validations.
 *
 * Key Responsibilities:
 * - String concatenation of adjacent strings
 * - String unquoting (removing quotes and processing escapes)
 * - Environment variable resolution
 * - @import directive detection and path resolution
 * - Basic token validation (numbers, keywords, etc.)
 *
 * The processor does NOT validate JSON structure (object/array nesting,
 * proper key-value pairs, etc.) - that's left to the final parser.
 */
template<template<typename> typename Tokenizer_, typename Dialect>
class SemanticProcessor {
public:
    using Tokenizer = PeekTokenWrapper<Tokenizer_<Dialect>>;
    using Token = SemanticToken;

    template<typename... TokenizerArgs>
    explicit constexpr SemanticProcessor(TokenizerArgs&&... args) noexcept
            : m_tokenizer{std::forward<TokenizerArgs>(args)...} {}

    /**
     * @brief Extract the next token from the input stream.
     * @return The next token in the sequence.
     * @throws ParseError if a semantic error is encountered.
     */
    [[nodiscard]] Token nextToken() {
        auto token = m_tokenizer.nextToken();
        m_position = token.position;

        if (token.kind == LexicalToken::Kind::EndOfFile) {
            return makeToken_(Token::Kind::EndOfFile);
        }

        if (token.kind == LexicalToken::Kind::Delimiter) {
            if (token.value == "$") {
                token.value = parseEnvironmentVariable_();
                token.kind = LexicalToken::Kind::Literal;
            } else {
                return parseDelimiter_(token.value);
            }
        }

        if constexpr (Dialect::allowImportDirectives) {
            if (token.kind == LexicalToken::Kind::Literal && token.value.rfind("@import", 0) == 0) {
                token.value = removeLeadingSpaces_(token.value.substr(7));
                std::string importPath = extractStringPart_(token, /*isLast=*/!hasMoreStringParts_()) + parseStringTail_();
                if (importPath.empty()) {
                    throw error_("Expected import path after '@import'");
                }
                return makeToken_(Token::Kind::Import, std::move(importPath));
            }
        }

        // Fast path: handle single literal (no concatenation)
        if (!hasMoreStringParts_() && token.kind == LexicalToken::Kind::Literal) {
            return parseLiteral_(token.value);
        }

        // Build string (single or concatenated)
        std::string result = extractStringPart_(token, /*isLast=*/!hasMoreStringParts_());
        return makeToken_(Token::Kind::String, std::move(result + parseStringTail_()));
    }

private:
    Token parseDelimiter_(std::string_view sv) const {
        assert(sv.size() == 1);

        switch (sv.front()) {
        case '{': return makeToken_(Token::Kind::ObjectBegin);
        case '}': return makeToken_(Token::Kind::ObjectEnd);
        case '[': return makeToken_(Token::Kind::ArrayBegin);
        case ']': return makeToken_(Token::Kind::ArrayEnd);
        case ',': return makeToken_(Token::Kind::Comma);
        case ':': return makeToken_(Token::Kind::Colon);
        default:
            throw error_("Unknown delimiter: " + char(sv.front()));
        }
    }

    /**
     * @brief Parses an environment variable reference and returns its value.
     *
     * Supports two forms:
     * - `$NAME`
     * - `${NAME}`
     * @todo support `${NAME:-default}` form
     *
     * The method consumes tokens from the tokenizer and expects the current
     * position to be right after the '$' symbol.
     *
     * @return A string view pointing to the environment variable value.
     *
     * @throws ParseError If:
     * - The syntax of the environment variable is invalid
     * - The variable name is missing or malformed
     * - The referenced environment variable does not exist
     *
     * @warning The returned std::string_view points directly to the memory
     * managed by the C runtime (`std::getenv`). Its lifetime is tied to the
     * process environment and must not be assumed to be stable across calls
     * that modify environment variables.
     */
    std::string_view parseEnvironmentVariable_() {
        auto token = m_tokenizer.nextToken();
        const bool isBracketed = (token.kind == LexicalToken::Kind::Delimiter);
        if (isBracketed) {
            if (token.value == "{") {
                token = m_tokenizer.nextToken();
            } else {
                throw error_("Unexpected delimiter '" + std::string(token.value) +
                            "' after '$'; expected '{' or variable name");
            }
        }

        if (token.kind != LexicalToken::Kind::Literal) {
            throw error_("Expected environment variable name, got '" +
                        std::string(token.value) + "'");
        }

        const std::string envName(removeTrailingSpaces_(token.value));

        if (isBracketed) {
            token = m_tokenizer.nextToken();

            if (token.kind != LexicalToken::Kind::Delimiter || token.value != "}") {
                throw error_("Unterminated environment variable '${" + envName +
                            "}', expected closing '}'");
            }
        }

        const char* rawValue = std::getenv(envName.c_str());
        if (rawValue == nullptr) {
            throw error_("Environment variable '" + envName + "' is not defined");
        }

        // NOTE: The returned view references memory owned by the environment.
        return std::string_view(rawValue);
    }

    Token parseLiteral_(std::string_view raw) const {
        const auto sv = removeTrailingSpaces_(raw);

        // Handle keyword
        if (sv == "true")  return makeToken_(Token::Kind::Boolean, true);
        if (sv == "false") return makeToken_(Token::Kind::Boolean, false);
        if (sv == "null")  return makeToken_(Token::Kind::Null, nullptr);

        // Handle integer
        if (std::intmax_t integer; auto r = parseNumeric(sv, integer)) {
            if (r && r.ptr == sv.data() + sv.length()) {
                return makeToken_(Token::Kind::Integer, integer);
            }
        }

        // Handle floating
        if (long double floating; auto r = parseNumeric(sv, floating)) {
            if (r && r.ptr == sv.data() + sv.length()) {
                return makeToken_(Token::Kind::Floating, floating);
            }
        }

        // Unknown literal
        if constexpr (Dialect::treatUnknownLiteralsAsString) {
            if constexpr (Dialect::allowEscapesInLiterals) {
                return makeToken_(Token::Kind::String, std::move(resolveEscapedString_(sv)));
            } else {
                return makeToken_(Token::Kind::String, std::move(std::string(sv)));
            }
        }

        throw error_("Invalid literal: '" + std::string(sv) + "'");
    }

    std::string parseStringTail_() {
        std::string result;
        while (hasMoreStringParts_()) {
            auto token = m_tokenizer.nextToken();
            if (token.kind == Tokenizer::Token::Kind::Delimiter) {
                assert(token.value == "$");
                token.value = parseEnvironmentVariable_();
                token.kind = Tokenizer::Token::Kind::Literal;
            }
            result += extractStringPart_(token, /*isLast=*/!hasMoreStringParts_());
        }
        return result;
    }

    /**
     * @brief Determines whether the current string token should be concatenated
     * with subsequent tokens.
     *
     * This method inspects the next lexical token without consuming it and decides
     * whether it belongs to the same logical string according to the dialect rules.
     *
     * @return True if additional tokens should be consumed as part of the current
     * string; false if the current token terminates the string.
     *
     * @note When string concatenation is disabled in the dialect, this always returns false.
     */
    constexpr bool hasMoreStringParts_() const {
        if constexpr (Dialect::allowStringConcatenation) {
            auto next = m_tokenizer.peekToken();
            return (next.kind != LexicalToken::Kind::EndOfFile)
                && (next.kind != LexicalToken::Kind::Delimiter || next.value == "$");
        } else {
            return false;
        }
    }

    /**
     * @brief Converts a lexical token into a string fragment.
     *
     * Depending on the token type, this method:
     * - Resolves escape sequences for literals
     * - Removes quotes for string tokens
     * - Optionally trims trailing whitespace for the final fragment
     *
     * @param token   The lexical token to convert.
     * @param isLast  Indicates whether this is the final fragment in the string.
     *                Trailing whitespace is removed only for the last literal fragment.
     *
     * @return A string containing the normalized fragment.
     *
     * @throws ParseError If the token type is not valid in a string context.
     *
     * @note This method does not perform concatenation; it only processes a single fragment.
     */
    std::string extractStringPart_(const typename Tokenizer::Token& token, bool isLast) const {
        if (token.kind == Tokenizer::Token::Kind::Literal) {
            auto sv = isLast
                ? removeTrailingSpaces_(token.value)
                : token.value;

            return resolveEscapedString_(sv);
        }

        if (token.kind == Tokenizer::Token::Kind::String) {
            return unquoteString_(token.value);
        }

        throw error_("Invalid token '" + std::string(token.value) + "' in string expression");
    }

    Token makeToken_(Token::Kind t) const {
        return Token{t, m_position};
    }

    template<typename T>
    Token makeToken_(Token::Kind t, T&& v) const {
        return Token{t, Token::Value{std::forward<T>(v)}, m_position};
    }

private: // Other methods
    /**
     * @brief Remove quotes and process escape sequences in a string literal.
     * @param string The quoted string literal (including quotes)
     * @return Unquoted string with escape sequences processed
     * @throws parse_error on invalid escape sequences
     */
    std::string unquoteString_(std::string_view string) const {
        assert(string.size() >= 2);
        assert(string.front() == string.back());
        assert(string.front() == '\'' || string.front() == '\"');
        if constexpr (Dialect::allowTripleQuotes) {
            const auto len = string.length();
            if (len >= 6 && string[1] == string[0] && string[2] == string[1]
                    && string[len - 2] == string[len - 1] && string[len - 3] == string[len - 2]) {
                return resolveEscapedString_(string.substr(3u, len - 6u));
            }
        }
        return resolveEscapedString_(string.substr(1u, string.length() - 2u));
    }

    /**
     * @brief Process escape sequences in the string.
     * @param string The string literal
     * @return String with escape sequences processed
     * @throws parse_error on invalid escape sequences
     *
     * Handles standard JSON escape sequences:
     * - \' -> '
     * - \" -> "
     * - \\ -> \
     * - \b -> backspace
     * - \f -> form feed
     * - \n -> newline
     * - \r -> carriage return
     * - \t -> tab
     * - \uXXXX -> Unicode character (basic support)
     */
    std::string resolveEscapedString_(std::string_view string) const {
        std::string result;
        result.reserve(string.size());

        bool escaped = false;
        for (size_t i = 0; i < string.size(); ++i) {
            auto c = string[i];
            if (escaped) {
                switch (c) {
                case '\'': result += '\''; break;
                case '"':  result += '\"'; break;
                case '\\': result += '\\'; break;
                case 'b':  result += '\b'; break;
                case 'f':  result += '\f'; break;
                case 'n':  result += '\n'; break;
                case 'r':  result += '\r'; break;
                case 't':  result += '\t'; break;

                case 'u': { // Basic Unicode escape handling (\uXXXX)
                    if (i + 4u >= string.size()) {
                        throw error_("Invalid \\u escape");
                    }

                    unsigned code = 0;
                    for (int j = 0; j < 4; ++j) {
                        char h = string[++i];
                        code <<= 4;

                        if (h >= '0' && h <= '9') code |= (h - '0');
                        else if (h >= 'a' && h <= 'f') code |= (h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') code |= (h - 'A' + 10);
                        else throw error_("Invalid hex in \\u escape");
                    }

                    // Basic UTF-8 encoding (BMP only)
                    if (code <= 0x7F) {
                        result += static_cast<char>(code);
                    } else if (code <= 0x7FF) {
                        result += static_cast<char>(0xC0 | (code >> 6));
                        result += static_cast<char>(0x80 | (code & 0x3F));
                    } else {
                        result += static_cast<char>(0xE0 | (code >> 12));
                        result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                        result += static_cast<char>(0x80 | (code & 0x3F));
                    }
                    break;
                }

                default:
                    throw error_("Unknown escape sequence");
                }
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else {
                result += c;
            }
        }

        if (escaped) {
            throw error_("Unterminated escape sequence");
        }
        return result;
    }

    /**
     * @brief Trims trailing whitespaces from a string view.
     * Required because tokenizer may optionally preserve trailing whitespaces.
     */
    static std::string_view removeTrailingSpaces_(std::string_view sv) noexcept {
        auto lastNonSpace = sv.find_last_not_of(" \t\n\r\f\v");
        if (lastNonSpace == std::string_view::npos) {
            return sv.substr(0u, 0u);  // Empty view
        }
        return sv.substr(0u, lastNonSpace + 1u);  // Include the last non-space char
    }

    /**
     * @brief Trims leading whitespaces from a string view.
     */
    static std::string_view removeLeadingSpaces_(std::string_view sv) noexcept {
        auto firstNonSpace = sv.find_first_not_of(" \t\n\r\f\v");
        if (firstNonSpace == std::string_view::npos) {
            return sv.substr(0u, 0u);  // Empty view
        }
        return sv.substr(firstNonSpace);
    }

    [[nodiscard]] ParseError error_(const std::string& msg) const {
        return ParseError(msg, m_position);
    }

private:
    Tokenizer m_tokenizer;
    TokenPosition m_position;
};
using JsonSemanticProcessor = SemanticProcessor<Tokenizer, StrictJsonSemanticDialect>;
using Json5eSemanticProcessor = SemanticProcessor<Tokenizer, Json5eSemanticDialect>;

} // namespace CxxUtils::json5e

#endif // CXX_UTILS_JSON5E_SEMANTIC_PROCESSOR_H
