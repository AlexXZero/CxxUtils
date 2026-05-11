#ifndef CXX_UTILS_JSON5E_JSON_PARSER_H
#define CXX_UTILS_JSON5E_JSON_PARSER_H

#include "common.h"
#include "semantic_processor.h"
#include <nlohmann/json.hpp>
#include <unordered_set>
#include <filesystem>
#include <fstream>

namespace CxxUtils::json5e {

struct Json5eDialect : public Json5eSemanticDialect {
    static constexpr bool allowTrailingComma = true;
    static constexpr bool allowImplicitArrayElements = true;
};

struct StrictJsonDialect : public StrictJsonSemanticDialect {
    static constexpr bool allowTrailingComma = false;
    static constexpr bool allowImplicitArrayElements = false;
};

/**
 * @brief JSON Structure Parser: Builds JSON document from semantic tokens.
 *
 * This is the highest-level parser that assembles the final JSON document
 * from processed semantic tokens. It validates the structural integrity of
 * the document and constructs the corresponding JSON object tree.
 *
 * Key Responsibilities:
 * - JSON syntax validation (proper nesting of objects and arrays)
 * - Key-value pair processing (ensures keys are strings)
 * - Import resolution (loads and recursively parses imported files)
 * - Circular import detection (prevents infinite recursion)
 * - Path resolution (handles relative and absolute import paths)
 * - Final JSON document construction
 */
template<typename Dialect>
class JsonParser {
public:
    using SemanticProcessor = PeekTokenWrapper<json5e::SemanticProcessor<Tokenizer, Dialect>>;

    /**
     * @brief Construct a JSON parser for the given input content.
     *
     * Initializes the parser with a semantic token stream and optional source metadata.
     * The source path is used for resolving relative imports and for error reporting.
     *
     * @param content Input JSON/JSON5e text.
     * @param sourcePath Path to the source file (used for resolving imports).
     * @param importStack Optional pointer to an import tracking set used to detect
     *        circular dependencies. If not provided, a new internal stack is created.
     *
     * @note When importStack is not provided, the parser assumes it is the root
     *       of the import chain and initializes tracking automatically.
     */
    explicit JsonParser(std::string_view content,
                        std::filesystem::path sourcePath = {},
                        std::unordered_set<std::string>* importStack = nullptr) noexcept
            : m_semanticProcessor(content)
            , m_source(sourcePath)
            , m_importStack{importStack ? *importStack : m_ownedImportStack}
    {
        if (importStack == nullptr && !m_source.empty()) {
            m_importStack.insert(m_source);
        }
    }

    /**
     * @brief Parse the entire input into a JSON value.
     *
     * This function parses a single JSON value from the input and ensures that
     * no trailing tokens remain after parsing is complete.
     *
     * @tparam JsonType Target JSON representation type (defaults to nlohmann::json).
     * @return Parsed JSON value.
     *
     * @throws ParseError If the input is structurally invalid or contains
     *         unexpected trailing tokens.
     */
    template<typename JsonType = nlohmann::json>
    [[nodiscard]] JsonType parseDocument() {
        auto value = parseValue_<JsonType>();

        auto next = m_semanticProcessor.nextToken();
        if (next.kind != SemanticToken::Kind::EndOfFile) {
            throw error_("Unexpected trailing content");
        }

        return value;
    }

private:
    /**
     * @brief Parse a single JSON value.
     *
     * Dispatches parsing based on the next semantic token:
     * - Objects and arrays are parsed recursively
     * - Primitive values are directly converted
     *
     * @tparam JsonType Target JSON representation type.
     * @return Parsed JSON value.
     *
     * @throws ParseError If an unexpected token is encountered.
     */
    template<typename JsonType>
    JsonType parseValue_() {
        auto token = m_semanticProcessor.nextToken();
        m_position = token.position;

        switch (token.kind) {
        case SemanticToken::Kind::ObjectBegin:
            return parseObject_<JsonType>();

        case SemanticToken::Kind::ArrayBegin:
            return parseArray_<JsonType>();

        case SemanticToken::Kind::String:
            return JsonType(std::get<std::string>(token.value));

        case SemanticToken::Kind::Integer:
            return JsonType(std::get<std::intmax_t>(token.value));

        case SemanticToken::Kind::Floating:
            return JsonType(std::get<long double>(token.value));

        case SemanticToken::Kind::Boolean:
            return JsonType(std::get<bool>(token.value));

        case SemanticToken::Kind::Null:
            return JsonType(nullptr);

        case SemanticToken::Kind::Import:
            return resolveImport_<JsonType>(std::get<std::string>(token.value));

        default:
            throw error_("Unexpected token in value");
        }
    }

    /**
     * @brief Parse a JSON object.
     *
     * Parses key-value pairs enclosed in '{' and '}'.
     * Keys must be strings. Values are parsed recursively.
     *
     * Supports dialect-specific features:
     * - Optional trailing commas
     * - Import directives (if enabled)
     *
     * @tparam JsonType Target JSON representation type.
     * @return Parsed JSON object.
     *
     * @throws ParseError If object structure is invalid
     *         (e.g. missing colon, invalid key, malformed separators).
     *
     * @note It assumes that ObjectBegin token was processed by `parseValue_`
     */
    template<typename JsonType>
    JsonType parseObject_() {
        using TokenType = typename SemanticToken::Kind;
        JsonType object = JsonType::object();

        // Handle empty object
        auto token = m_semanticProcessor.nextToken();
        if (token.kind == TokenType::ObjectEnd) {
            return object;
        }

        while (true) {
            // Parse object entry (`key:value` or `import`)
            if (token.kind == TokenType::String) {
                auto key = std::get<std::string>(token.value);

                token = m_semanticProcessor.nextToken();
                if (token.kind != TokenType::Colon) {
                    throw error_("Expected colon between object key and value");
                }

                object[key] = parseValue_<JsonType>();
            } else if (token.kind == TokenType::Import) {
                object.update(resolveImport_<JsonType>(std::get<std::string>(token.value)));
            } else {
                throw error_("Object keys must be strings");
            }

            // Parse object separator (`,` or `}`)
            token = m_semanticProcessor.nextToken();
            if (token.kind == TokenType::ObjectEnd) {
                return object;
            } else if (token.kind == TokenType::Comma) {
                token = m_semanticProcessor.nextToken();
                if constexpr (Dialect::allowTrailingComma) {
                    if (token.kind == TokenType::ObjectEnd) {
                        return object;
                    }
                }
            } else {
                throw error_("Expected object separator: ',' or '}'");
            }
        }
    }

    /**
     * @brief Parse a JSON array.
     *
     * Parses a sequence of values enclosed in '[' and ']'.
     * Values are parsed recursively.
     *
     * Supports dialect-specific features:
     * - Optional trailing commas
     * - Optional implicit empty elements (if enabled)
     *
     * @tparam JsonType Target JSON representation type.
     * @return Parsed JSON array.
     *
     * @throws ParseError If array structure is invalid.
     *
     * @note It assumes that open bracket was processed by `parseValue_`
     */
    template<typename JsonType>
    JsonType parseArray_() {
        using TokenType = typename SemanticToken::Kind;
        JsonType array = JsonType::array();

        // Handle empty array
        auto token = m_semanticProcessor.peekToken();
        if (token.kind == TokenType::ArrayEnd) {
            (void)m_semanticProcessor.nextToken(); // consume ']'
            return array;
        }

        while (true) {
            // Parse array entry
            if (Dialect::allowImplicitArrayElements && token.kind == TokenType::Comma) {
                array.push_back(JsonType::object());
            } else {
                array.push_back(parseValue_<JsonType>());
            }

            // Parse array separator (`,` or `]`)
            token = m_semanticProcessor.nextToken();
            if (token.kind == TokenType::ArrayEnd) {
                return array;
            } else if (token.kind == TokenType::Comma) {
                token = m_semanticProcessor.peekToken();
                if constexpr (Dialect::allowTrailingComma) {
                    if (token.kind == TokenType::ArrayEnd) {
                        (void)m_semanticProcessor.nextToken(); // consume ']'
                        return array;
                    }
                }
            } else {
                throw error_("Expected array separator: ',' or ']'");
            }
        }
    }

    /**
     * @brief Resolve and parse an imported JSON file.
     *
     * Loads the specified file, parses it recursively, and returns the resulting JSON value.
     * Relative paths are resolved against the current source file location.
     *
     * Circular imports are detected using an import stack.
     *
     * @tparam JsonType Target JSON representation type.
     * @param importPath Path to the file to import.
     * @return Parsed JSON value from the imported file.
     *
     * @throws ParseError If:
     *         - The file does not exist
     *         - The file cannot be opened
     *         - A circular import is detected
     *         - Parsing of the imported file fails
     */
    template<typename JsonType>
    JsonType resolveImport_(const std::string& importPath) {
        std::filesystem::path fullPath;
        if (std::filesystem::path(importPath).is_absolute() || m_source.empty()) {
            fullPath = std::filesystem::path(importPath);
        } else {
            fullPath = m_source.parent_path() / importPath;
        }

        std::string canonical = std::filesystem::weakly_canonical(fullPath).string();
        if (m_importStack.count(canonical)) {
            throw error_("Circular import detected: " + importPath);
        }

        m_importStack.insert(canonical);
        std::ifstream file(fullPath);
        if (!file.is_open()) {
            throw error_("Cannot open import: " + fullPath.string());
        }
        std::string content((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());

        JsonParser<Dialect> nested(std::string_view(content), fullPath, &m_importStack);
        auto result = nested.template parseDocument<JsonType>();
        m_importStack.erase(canonical);

        return result;
    }

    /**
     * @brief Create a parse error at the current parser position.
     *
     * @param msg Error message.
     * @return ParseError object containing message and source position.
     */
    [[nodiscard]] ParseError error_(const std::string& msg) const {
        if (m_source.empty()) {
            return ParseError(msg, m_position);
        } else {
            return ParseError(m_source.string() + ": " + msg, m_position);
        }
    }

private:
    SemanticProcessor m_semanticProcessor;
    std::filesystem::path m_source;
    TokenPosition m_position;

    std::unordered_set<std::string> m_ownedImportStack;
    std::unordered_set<std::string>& m_importStack;
};

using Json5eParser = JsonParser<Json5eDialect>;
using StrictJsonParser = JsonParser<StrictJsonDialect>;

} // namespace CxxUtils::json5e

#endif // CXX_UTILS_JSON5E_JSON_PARSER_H
