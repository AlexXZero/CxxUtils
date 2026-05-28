#include "UTest.hpp"
#include <CxxUtils/json5e/semantic_processor.h>

using SemanticProcessor = CxxUtils::json5e::SemanticProcessor<CxxUtils::json5e::Tokenizer, CxxUtils::json5e::Json5eSemanticDialect>;

UTEST(SemanticProcessor_BasicJson)
{
    // Given:
    std::string json = R"({
        "name": "test",
        "array": [],
        "value": 42,
        "enabled": true,
        "nothing": null
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "name"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, "test"},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "array"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::ArrayBegin},
        {SemanticProcessor::Token::Kind::ArrayEnd},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "value"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Integer, 42},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "enabled"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Boolean, true},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "nothing"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Null, nullptr},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    // When:
    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_CommentsAreSkipped)
{
    // Given:
    std::string json = R"({
        "a": 1, // comment
        /* multi-line */
        "b": 2
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "a"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Integer, 1},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "b"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Integer, 2},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    // When / Then same as usual
    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_StringConcatenation)
{
    // Given:
    std::string json = R"({
        msg: "Hello " "World" "!"
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "msg"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, "Hello World!"},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_UnquotedIdentifier)
{
    // Given:
    std::string json = R"({
        width: 15% +10px
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "width"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, "15% +10px"},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_TripleQuotedValue)
{
    // Given:
    std::string json = R"({
        text: """ "text" """
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "text"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, " \"text\" "},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_EmptyTripleQuotedText)
{
    // Given:
    std::string json = R"("""""")";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::String, ""},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_NumberFormats)
{
    // Given:
    std::string json = R"({
        dec: 42,
        hex: 0x1e10,
        bin: 0b1010,
        float: 1.5e2
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "dec"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Integer, 42},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "hex"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Integer, 0x1e10},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "bin"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Integer, 0b1010},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "float"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Floating, 1.5e2},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_ImportDirective)
{
    // Given:
    std::string json = R"({
        data: @import "file.json",
        data2: @import file2.json,
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "data"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Import, "file.json"},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::String, "data2"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Import, "file2.json"},
        {SemanticProcessor::Token::Kind::Comma},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_EnvVariableSimple)
{
    // Given:
    setenv("TEST_VAR", "hello", 1);

    std::string json = R"({
        value: $TEST_VAR
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "value"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, "hello"},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    // When:
    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    // Then:
    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

#if 0
UTEST(SemanticProcessor_EnvVariableWithDefault)
{
    // Given:
    unsetenv("MISSING_VAR");

    std::string json = R"({
        value: ${MISSING_VAR:-"fallback"}
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "value"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, "fallback"},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}
#endif

UTEST(SemanticProcessor_EnvVariableNumber)
{
    // Given:
    setenv("PORT", "8080", 1);

    std::string json = R"({
        port: $PORT
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "port"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::Integer, 8080},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_MixedConcatenation)
{
    // Given:
    setenv("USER", "John", 1);

    std::string json = R"({
        msg: "Hello " $USER "!" ' Number: ' 42" hex=" 0x10
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "msg"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, "Hello John! Number: 42 hex=0x10"},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_EscapedCharactersConcatenation)
{
    // Given:
    std::string json = R"({
        msg: "line1\n" "line2\t" "quote: \""
    })";

    SemanticProcessor parser(json);

    const std::vector<SemanticProcessor::Token> expected = {
        {SemanticProcessor::Token::Kind::ObjectBegin},

        {SemanticProcessor::Token::Kind::String, "msg"},
        {SemanticProcessor::Token::Kind::Colon},
        {SemanticProcessor::Token::Kind::String, "line1\nline2\tquote: \""},

        {SemanticProcessor::Token::Kind::ObjectEnd},
        {SemanticProcessor::Token::Kind::EndOfFile},
    };

    std::vector<SemanticProcessor::Token> tokens;
    do {
        tokens.emplace_back(parser.nextToken());
    } while (tokens.back().kind != SemanticProcessor::Token::Kind::EndOfFile);

    UTEST_ASSERT_EQUAL(expected.size(), tokens.size());
    for (auto i = 0u; i < expected.size(); i++) {
        UTEST_ASSERT_EQUAL(expected[i].kind, tokens[i].kind);
        std::visit([&](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, std::string>)
                UTEST_ASSERT_EQUAL_STRING(std::get<std::string>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, intmax_t>)
                UTEST_ASSERT_EQUAL(std::get<intmax_t>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, long double>)
                UTEST_ASSERT_EQUAL(std::get<long double>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, bool>)
                UTEST_ASSERT_EQUAL(std::get<bool>(expected[i].value), arg);
            else if constexpr (std::is_same_v<T, std::nullptr_t>)
                UTEST_ASSERT_EQUAL(std::get<std::nullptr_t>(expected[i].value), arg);
            else
                UTEST_FAIL("non-exhaustive visitor!");
        }, tokens[i].value);
    }
}

UTEST(SemanticProcessor_EnvVariableMissingError)
{
    // Given:
    unsetenv("UNDEFINED_VAR");

    std::string json = R"({
        value: $UNDEFINED_VAR
    })";

    // When:
    try {
        SemanticProcessor parser(json);
        while (parser.nextToken().kind != SemanticProcessor::Token::Kind::EndOfFile);
    }

    // Then:
    catch (CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING(e.what(), "Environment variable 'UNDEFINED_VAR' is not defined");
        UTEST_ASSERT_EQUAL(e.position().offset, 17u);
        UTEST_ASSERT_EQUAL(e.position().line, 2u);
        UTEST_ASSERT_EQUAL(e.position().column, 16u);
    }
}

UTEST(SemanticProcessor_InvalidImportSyntaxError)
{
    // Given:
    std::string json = R"({
        data: @import
    })";

    // When:
    try {
        SemanticProcessor parser(json);
        while (parser.nextToken().kind != SemanticProcessor::Token::Kind::EndOfFile);
    }

    // Then:
    catch (CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING(e.what(), "Expected import path after '@import'");
        UTEST_ASSERT_EQUAL(e.position().offset, 16u);
        UTEST_ASSERT_EQUAL(e.position().line, 2u);
        UTEST_ASSERT_EQUAL(e.position().column, 15u);
    }
}
