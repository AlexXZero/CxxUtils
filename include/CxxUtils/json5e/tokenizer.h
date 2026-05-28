#ifndef CXX_UTILS_JSON5E_TOKENIZER_H
#define CXX_UTILS_JSON5E_TOKENIZER_H

#include "common.h"

namespace CxxUtils::json5e {

/**
 * @brief Strict RFC-compatible JSON lexical rules.
 *
 * Supports only standard JSON syntax:
 * - Double-quoted strings
 * - No comments
 * - No whitespace-preserving literals
 * - No extended delimiters
 */
struct StrictJsonTokenizerDialect {
    static constexpr std::string_view quotes{"\""};
    static constexpr std::string_view delimiters{"{}[]:,"};

    static constexpr bool allowComments = false;
    static constexpr bool allowTripleQuotes = false;
    static constexpr bool produceCommentTokens = false;
    static constexpr bool allowEscapesInLiterals = false;
    static constexpr bool preserveWhitespaceInLiterals = false;
};

/**
 * @brief Extended JSON5e lexical rules.
 *
 * Enables custom syntax extensions beyond standard JSON:
 * - Single-quoted strings
 * - C/C++ style comments
 * - Unquoted literals with preserved internal whitespace
 * - '$' delimiter for environment variable parsing
 *
 * Intended for use with matching semantic/parser stages that understand
 * the extended syntax.
 */
struct Json5eTokenizerDialect {
    static constexpr std::string_view quotes{"\"\'"};
    static constexpr std::string_view delimiters{"{}[]:,$"};
    static constexpr std::string_view lineCommentBegin = "//";
    static constexpr std::string_view blockCommentBegin = "/*";
    static constexpr std::string_view blockCommentEnd   = "*/";

    static constexpr bool allowComments = true;
    static constexpr bool allowTripleQuotes = true;
    static constexpr bool produceCommentTokens = false;
    static constexpr bool allowEscapesInLiterals = true;
    static constexpr bool preserveWhitespaceInLiterals = true;
};

/**
 * @brief Raw lexical token produced by the tokenizer.
 *
 * The token value references the original input buffer and remains valid
 * only while the source content outlives the tokenizer/token.
 */
struct LexicalToken {
    enum class Kind {
        Delimiter,  ///< Structural or syntax delimiter character (e.g. {}[]:,)
        String,     ///< Raw quoted string including quote characters
        Literal,    ///< Raw unquoted token (e.g. numbers, keywords, identifiers)
        Comment,    ///< Line or block comment including comment start/end sequences
        EndOfFile,  ///< End of input stream
    };

    Kind kind;              ///< Token kind
    std::string_view value; ///< View into the original content for this token
    TokenPosition position; ///< Token position

    LexicalToken(Kind k, std::string_view v, TokenPosition p = {})
            : kind{k}, value{v}, position{p} {}
};

/**
 * @brief Lexical tokenizer for JSON/JSON5e dialects.
 *
 * Converts raw character input into lexical tokens while preserving
 * the original token text.
 *
 * Responsibilities:
 * - Skip ignored input (whitespace/comments)
 * - Detect token boundaries
 * - Track source position
 *
 * Non-responsibilities:
 * - Number parsing/validation
 * - Escape sequence decoding
 * - Keyword recognition
 * - Semantic interpretation
 *
 * @tparam Dialect Compile-time lexical dialect configuration.
 */
template<typename Dialect>
class Tokenizer {
    using size_type = TokenPosition::size_type;
public:
    using Token = LexicalToken;

    explicit constexpr Tokenizer(std::string_view content) noexcept
            : m_content{content}, m_position{0u, 1u, 1u} {}

    /**
     * @brief Extract the next lexical token from the input stream.
     *
     * Skips ignored input according to the selected dialect before reading
     * the next token.
     *
     * @return Next token in the stream.
     *
     * @throws ParseError
     *         If malformed lexical input is encountered
     *         (e.g. unterminated string/comment).
     */
    [[nodiscard]] Token nextToken() {
        skipIgnored_();

        if (isEof_()) {
            return makeToken_<Token::Kind::EndOfFile>();
        }

        if constexpr (Dialect::allowComments && Dialect::produceCommentTokens) {
            if (startsLineComment_()) {
                return makeToken_<Token::Kind::Comment>(lineCommentLength_());
            }
            if (startsBlockComment_()) {
                return makeToken_<Token::Kind::Comment>(blockCommentLength_());
            }
        }

        const char current = current_();

        if (isDelimiter_(current)) {
            return makeToken_<Token::Kind::Delimiter>(1u);
        }

        if (isQuote_(current)) {
            return parseString_();
        }

        return parseLiteral_();
    }

private:
    /**
     * @brief Skip all ignored input at the current position.
     *
     * Ignored input may include:
     * - Whitespace
     * - Comments (if enabled by dialect)
     */
    void skipIgnored_() {
        while (!isEof_()) {
            if (isSpace_(current_())) {
                advance_(1u);
                continue;
            }

            if constexpr (Dialect::allowComments && !Dialect::produceCommentTokens) {
                if (startsLineComment_()) {
                    advance_(lineCommentLength_());
                    continue;
                }

                if (startsBlockComment_()) {
                    advance_(blockCommentLength_());
                    continue;
                }
            }

            break;
        }
    }

    /**
     * @brief Parse a quoted string token.
     *
     * Assumes the current character is a valid quote character.
     *
     * @return Complete raw string token including quote characters.
     * @throws ParseError If the string is unterminated.
     */
    [[nodiscard]] Token parseString_() {
        const char quote = current_();
        const bool isTripleQuoted = isTripleQuoteAt_(quote, 0u);
        size_type length = isTripleQuoted ? 3u : 1u;
        bool escaped = false;
        assert(isQuote_(quote));

        while (offset_() + length < m_content.size()) {
            const char c = peek_(length);

            if (escaped) {
                escaped = false; // Escaped character, continue
            } else if (isEscape_(c)) {
                escaped = true; // Start of escape sequence
            } else if (c == quote) {
                if (!isTripleQuoted) return makeToken_<Token::Kind::String>(length + 1u);
                if (isTripleQuoteAt_(quote, length)) return makeToken_<Token::Kind::String>(length + 3u);
            } // else the character is part of string content

            ++length;
        }

        throw error_("Unterminated string");
    }

    /**
     * @brief Parse an unquoted literal token.
     *
     * Literal termination rules depend on the active dialect.
     *
     * @return Raw literal token.
     * @throws ParseError If an unterminated escape sequence is encountered.
     */
    [[nodiscard]] Token parseLiteral_() {
        size_type length = 0u;
        bool escaped = false;

        while (offset_() + length < m_content.size()) {
            const char c = peek_(length);

            if constexpr (Dialect::allowEscapesInLiterals) {
                if (escaped) {
                    escaped = false;
                    ++length;
                    continue;
                } else if (isEscape_(c)) {
                    escaped = true;
                    ++length;
                    continue;
                }
            }

            if (isDelimiter_(c) || isQuote_(c)) {
                break;
            }

            if constexpr (!Dialect::preserveWhitespaceInLiterals) {
                if (isSpace_(c)) {
                    break;
                }
            }

            if constexpr (Dialect::allowComments) {
                if (startsCommentAt_(offset_() + length)) {
                    break;
                }
            }

            ++length;
        }

        if constexpr (Dialect::allowEscapesInLiterals) {
            if (escaped) {
                throw error_("Unterminated escape sequence");
            }
        }

        return makeToken_<Token::Kind::Literal>(length);
    }

private: // Character Classification Helpers
    [[nodiscard]] static constexpr bool isDelimiter_(char c) noexcept {
        return Dialect::delimiters.find(c) != std::string_view::npos;
    }
    [[nodiscard]] static constexpr bool isQuote_(char c) noexcept {
        return Dialect::quotes.find(c) != std::string_view::npos;
    }
    [[nodiscard]] static constexpr bool isEscape_(char c) noexcept {
        return c == '\\';
    }
    [[nodiscard]] static constexpr bool isSpace_(char c) noexcept {
        return std::isspace(static_cast<unsigned char>(c));
    }

     /**
     * @brief Check if current position starts a triple quote.
     */
    [[nodiscard]] bool isTripleQuoteAt_(char quote, size_type offset) const noexcept {
        assert(isQuote_(quote));
        if constexpr (Dialect::allowTripleQuotes) {
            if (offset_() + offset + 3u <= m_content.size()) {
                return peek_(offset + 0u) == quote
                    && peek_(offset + 1u) == quote
                    && peek_(offset + 2u) == quote;
            }
        }
        return false;
    }

private: // Comment Helpers
    [[nodiscard]] bool sequenceStartsAt_(std::string_view sequence, size_type offset) const noexcept {
        if (offset + sequence.length() > length_()) return false;
        return m_content.compare(offset, sequence.size(), sequence) == 0;
    }
    [[nodiscard]] bool startsLineComment_() const noexcept {
        return sequenceStartsAt_(Dialect::lineCommentBegin, offset_());
    }
    [[nodiscard]] bool startsBlockComment_() const noexcept {
        return sequenceStartsAt_(Dialect::blockCommentBegin, offset_());
    }
    [[nodiscard]] bool startsCommentAt_(size_type offset) const noexcept {
        return sequenceStartsAt_(Dialect::lineCommentBegin, offset)
            || sequenceStartsAt_(Dialect::blockCommentBegin, offset);
    }
    [[nodiscard]] size_type lineCommentLength_() const {
        // Line comment ends at non-escaped newline or EOF
        for (size_type i = 2u; i < length_() - offset_(); i++) {
            if (peek_(i) == '\n' && !isEscape_(peek_(i - 1))) {
                return i; // Return length including '\n'
            }
        }
        return length_() - offset_();
    }
    [[nodiscard]] size_type blockCommentLength_() const {
        // Block comment ends with "*/" followed "/*"
        size_type end = m_content.find(Dialect::blockCommentEnd, offset_() + Dialect::blockCommentBegin.length());
        if (end == std::string_view::npos) {
            throw error_("Unterminated multi-line comment");
        }
        // Return length including the "*/"
        return (end + Dialect::blockCommentEnd.length()) - offset_();
    }

private: // Position control methods
    [[nodiscard]] constexpr size_type offset_() const noexcept { return m_position.offset; }
    [[nodiscard]] constexpr size_type length_() const noexcept { return m_content.length(); }
    [[nodiscard]] constexpr bool isEof_() const noexcept { return offset_() >= length_(); }
    [[nodiscard]] constexpr char current_() const noexcept { return peek_(0u); }

    [[nodiscard]] constexpr char peek_(size_type offset) const noexcept {
        size_type npos = offset_() + offset;
        assert(npos < length_());
        return m_content[npos];
    }

    constexpr void advance_(size_type n) noexcept {
        for (size_type i = 0u; i < n; i++) {
            if (current_() == '\n') {
                m_position.line++;
                m_position.column = 1;
            } else {
                m_position.column++;
            }
            m_position.offset++;
        }
    }

private: // Other methods
    /**
     * @brief Construct a token and advance the current position.
     *
     * @tparam kind Token kind to produce.
     * @param length Number of characters to consume.
     *
     * @return Constructed token referencing the consumed input range.
     */
    template<Token::Kind kind>
    [[nodiscard]] Token makeToken_(size_type length = 0u) {
        if constexpr (kind == Token::Kind::EndOfFile) {
            assert(m_position.offset >= m_content.size());
            assert(length == 0u);
        }

        auto positionBefore = m_position;
        auto substr = m_content.substr(m_position.offset, length);
        advance_(length);
        return Token{kind, substr, positionBefore};
    }

    [[nodiscard]] ParseError error_(const std::string& msg) const {
        return ParseError(msg, m_position);
    }

private:
    std::string_view m_content; ///< Input content view (non-owning)
    TokenPosition m_position;   ///< Current parsing position
};
using JsonTokenizer = Tokenizer<StrictJsonTokenizerDialect>;
using Json5eTokenizer = Tokenizer<Json5eTokenizerDialect>;

} // namespace CxxUtils::json5e

#endif // CXX_UTILS_JSON5E_TOKENIZER_H
