/**
 * @file json5e/common.h
 * @brief Common types and utilities for JSON5 parsing.
 *
 * This file provides the foundational components used throughout the JSON5 parser:
 * - Source position tracking (TokenPosition)
 * - Lexical error handling (ParseError)
 * - Tokenizer adapter for lookahead support (PeekTokenWrapper)
 */
#ifndef CXX_UTILS_JSON5E_COMMON_H
#define CXX_UTILS_JSON5E_COMMON_H

#include <string_view>
#include <stdexcept>
#include <optional>
#include <string>
#include <cassert>

namespace CxxUtils::json5e {

/**
 * @brief Represents a position within the source input.
 */
struct TokenPosition {
    using size_type = std::string_view::size_type;

    size_type offset;
    size_type line;
    size_type column;
};

/**
 * @brief Exception thrown when lexical or syntactic analysis fails.
 *
 * Contains both an error message and the source position where the
 * error was detected, enabling precise error reporting to users.
 */
class ParseError : public std::runtime_error {
public:
    ParseError(std::string message, TokenPosition position)
        : std::runtime_error(std::move(message)), m_position(position) {}
    [[nodiscard]] TokenPosition position() const noexcept { return m_position; }

private:
    TokenPosition m_position;
};

/**
 * @brief Wraps a tokenizer to add single-token lookahead (peek) capability.
 *
 * This adapter allows looking at the next token without consuming it,
 * enabling one-token lookahead for predictive parsing.
 *
 * @tparam Tokenizer The underlying tokenizer type. Must provide:
 *         - Token type alias
 *         - nextToken() method returning Token
 */
template<typename Tokenizer>
class PeekTokenWrapper {
public:
    using Token = typename Tokenizer::Token;

public:
    /**
     * @brief Construct the wrapper, forwarding arguments to the tokenizer.
     * @tparam TokenizerArgs Argument types for tokenizer construction
     * @param args Arguments to forward to the tokenizer's constructor
     */
    template<typename... TokenizerArgs>
    PeekTokenWrapper(TokenizerArgs&&... args) : m_tokenizer(std::forward<TokenizerArgs>(args)...) {}

    /**
     * @brief Extract the next token from the input stream.
     * @return The next token in the sequence.
     * @throws ParseError if an error is encountered.
     *
     * This method advances the parser position and returns the next token.
     * If a token was previously peeked at, it returns the cached token
     * and invalidates the cache.
     */
    Token nextToken() {
        // If we have a cached token from peekToken(), return it and clear cache
        if (m_nextToken.has_value()) {
            Token nextToken = std::move(m_nextToken.value());
            m_nextToken.reset();
            return nextToken;
        }

        // Otherwise parse the next token from current position
        return m_tokenizer.nextToken();
    }

    /**
     * @brief Look at the next token without consuming it.
     * @return The next token in the sequence.
     * @throws ParseError if a lexical error is encountered.
     *
     * This method allows one-token lookahead for predictive parsing.
     * The returned token is cached and will be returned by the next
     * call to nextToken() without re-parsing.
     *
     * Multiple consecutive calls to peekToken() will return the same
     * token without advancing the parser position.
     */
    Token peekToken() const {
        // If we don't have a cached token, parse and cache it
        if (!m_nextToken.has_value()) {
            m_nextToken = m_tokenizer.nextToken();
        }
        return m_nextToken.value();
    }

private:
    mutable Tokenizer m_tokenizer; ///< Underlying tokenizer being wrapped
    mutable std::optional<Token> m_nextToken = std::nullopt; ///< Cached token from peekToken()
};

} // namespace CxxUtils::json5e

#endif // CXX_UTILS_JSON5E_COMMON_H
