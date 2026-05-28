#include "UTest.hpp"
#include <CxxUtils/json5e/tokenizer.h>

// Basic JSON syntax tests
UTEST(JsonTokenizer_BasicJson)
{
    using Tokenizer = CxxUtils::json5e::JsonTokenizer;

    // Given:
    std::string json = R"({
        "name": "test",
        "value": 42,
        "enabled": true
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{",            {0u, 1u, 1u}},
        {Tokenizer::Token::Kind::String,    "\"name\"",     {10u, 2u, 9u}},
        {Tokenizer::Token::Kind::Delimiter, ":",            {16u, 2u, 15u}},
        {Tokenizer::Token::Kind::String,    "\"test\"",     {18u, 2u, 17u}},
        {Tokenizer::Token::Kind::Delimiter, ",",            {24u, 2u, 23u}},
        {Tokenizer::Token::Kind::String,    "\"value\"",    {34u, 3u, 9u}},
        {Tokenizer::Token::Kind::Delimiter, ":",            {41u, 3u, 16u}},
        {Tokenizer::Token::Kind::Literal,   "42",           {43u, 3u, 18u}},
        {Tokenizer::Token::Kind::Delimiter, ",",            {45u, 3u, 20u}},
        {Tokenizer::Token::Kind::String,    "\"enabled\"",  {55u, 4u, 9u}},
        {Tokenizer::Token::Kind::Delimiter, ":",            {64u, 4u, 18u}},
        {Tokenizer::Token::Kind::Literal,   "true",         {66u, 4u, 20u}},
        {Tokenizer::Token::Kind::Delimiter, "}",            {75u, 5u, 5u}},
        {Tokenizer::Token::Kind::EndOfFile, "",             {76u, 5u, 6u}},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
        UTEST_ASSERT_EQUAL(expected[i].position.offset, tokens[i].position.offset);
        UTEST_ASSERT_EQUAL(expected[i].position.line, tokens[i].position.line);
        UTEST_ASSERT_EQUAL(expected[i].position.column, tokens[i].position.column);
    }
}

// Basic JSON-like syntax tests
UTEST(Json5eTokenizer_BasicJson)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        "name": "test",
        "value": 42,
        "enabled": true
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"name\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"test\""},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "\"value\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "42"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "\"enabled\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "true\n    "},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

struct Json5eWithEmitCommentsDialect : public CxxUtils::json5e::Json5eTokenizerDialect {
    static constexpr bool produceCommentTokens = true;
};

// Test single-line comments
UTEST(Json5eTokenizer_SingleLineComments)
{
    using Tokenizer = CxxUtils::json5e::Tokenizer<Json5eWithEmitCommentsDialect>;

    // Given:
    std::string json = R"({
        "name": "test", // this is a comment
        "value": 42 // another comment \
                        with escaped character
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"name\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"test\""},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Comment, "// this is a comment"},
        {Tokenizer::Token::Kind::String, "\"value\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "42 "},
        {Tokenizer::Token::Kind::Comment, "// another comment \\\n                        with escaped character"},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test multi-line comments
UTEST(Json5eTokenizer_MultiLineComments)
{
    using Tokenizer = CxxUtils::json5e::Tokenizer<Json5eWithEmitCommentsDialect>;

    // Given:
    std::string json = R"({
        /* Multi-line
           comment */
        "name": "test"
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::Comment, "/* Multi-line\n           comment */"},
        {Tokenizer::Token::Kind::String, "\"name\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"test\""},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test ignored comments
UTEST(Json5eTokenizer_IgnoredComments)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        /* Multi-line
           comment */
        "name": "test", // this is a comment
        "value": 42 // another comment \
                        with escaped character
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"name\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"test\""},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "\"value\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "42 "},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test single-quoted strings
UTEST(Json5eTokenizer_SingleQuotedStrings)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        'name': 'test',
        'value': 42
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "'name'"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "'test'"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "'value'"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "42\n    "},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

UTEST(Json5eTokenizer_TripleQuotedText)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        'lua': """ "text" """,
        'value': 42
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "'lua'"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"\"\" \"text\" \"\"\""},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "'value'"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "42\n    "},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

UTEST(Json5eTokenizer_EmptyTripleQuotedText)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"("""""")";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::String, "\"\"\"\"\"\""},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test escaped characters in strings
UTEST(Json5eTokenizer_EscapedStrings)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        "escaped": "Line1\nLine2\tTab",
        "quote": "She said \"Hello\""
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"escaped\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"Line1\\nLine2\\tTab\""},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "\"quote\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"She said \\\"Hello\\\"\""},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test multiline strings with line continuation
UTEST(Json5eTokenizer_MultilineStrings)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        "multiline": "This is a \
        multiline \
        string"
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"multiline\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"This is a \\\n        multiline \\\n        string\""},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test trailing commas
UTEST(Json5eTokenizer_TrailingCommas)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        "name": "test",
        "value": 42,
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"name\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"test\""},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "\"value\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "42"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test unquoted Literals (preserving whitespace)
UTEST(Json5eTokenizer_UnquotedLiterals)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        unquotedKey: 15% +10px,
        another:   value with   spaces
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::Literal, "unquotedKey"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "15% +10px"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "another"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "value with   spaces\n    "},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test enhanced numbers (hex, binary, underscores, explicit plus)
UTEST(Json5eTokenizer_EnhancedNumbers)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        hex: 0xFF,
        binary: 0b1010,
        underscore: 1_000_000,
        plus: +42,
        negative: -42,
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::Literal, "hex"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "0xFF"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "binary"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "0b1010"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "underscore"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "1_000_000"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "plus"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "+42"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "negative"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Literal, "-42"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test that values containing ':' must be quoted
UTEST(Json5eTokenizer_ColonInValueRequiresQuotes)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        "key": "value:with:colons",
        quoted_key: "value"
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"key\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"value:with:colons\""},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "quoted_key"},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"value\""},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test empty input
UTEST(Json5eTokenizer_EmptyInput)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = "";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test whitespace-only input
UTEST(Json5eTokenizer_WhitespaceOnly)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = "   \n\t   ";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test array syntax
UTEST(Json5eTokenizer_Arrays)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"([
        1,
        2,
        3
    ])";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "["},
        {Tokenizer::Token::Kind::Literal, "1"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "2"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "3\n    "},
        {Tokenizer::Token::Kind::Delimiter, "]"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

// Test nested structures
UTEST(Json5eTokenizer_NestedStructures)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        "array": [1, 2, 3],
        "object": {"key": "value"}
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"array\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Delimiter, "["},
        {Tokenizer::Token::Kind::Literal, "1"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "2"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Literal, "3"},
        {Tokenizer::Token::Kind::Delimiter, "]"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::String, "\"object\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"key\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"value\""},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}

UTEST(Json5eTokenizer_MixedQuoteTypes)
{
    using Tokenizer = CxxUtils::json5e::Json5eTokenizer;

    // Given:
    std::string json = R"({
        "double": "value" 'aaa' bbb  ccc,
    })";
    Tokenizer parser(json);
    const std::vector<Tokenizer::Token> expected = {
        {Tokenizer::Token::Kind::Delimiter, "{"},
        {Tokenizer::Token::Kind::String, "\"double\""},
        {Tokenizer::Token::Kind::Delimiter, ":"},
        {Tokenizer::Token::Kind::String, "\"value\""},
        {Tokenizer::Token::Kind::String, "'aaa'"},
        {Tokenizer::Token::Kind::Literal, "bbb  ccc"},
        {Tokenizer::Token::Kind::Delimiter, ","},
        {Tokenizer::Token::Kind::Delimiter, "}"},
        {Tokenizer::Token::Kind::EndOfFile, ""},
    };

    // When:
    std::vector<Tokenizer::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != Tokenizer::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        UTEST_ASSERT_EQUAL_STRING(expected[i].value, tokens[i].value);
    }
}
