#include "UTest.hpp"
#include <CxxUtils/json5e/json_parser.h>

using JsonParser = CxxUtils::json5e::Json5eParser;
using StrictJsonParser = CxxUtils::json5e::StrictJsonParser;

UTEST(JsonParser_InvalidArraySyntax)
{
    // Given:
    std::string json = "[1, 2, ]";  // Trailing comma not allowed in strict JSON
    StrictJsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Unexpected token in value", e.what());
    }
}

UTEST(JsonParser_BasicJson)
{
    // Given:
    std::string json = R"({
        "name": "test",
        "array": [34, 5.3],
        "value": 42,
        "enabled": true,
        "nothing": null
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

// Empty and nested structures
UTEST(JsonParser_EmptyObject)
{
    // Given:
    std::string json = "{}";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_EmptyArray)
{
    // Given:
    std::string json = "[]";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_NestedStructures)
{
    // Given:
    std::string json = R"({
        "nested": {
            "array": [1, 2, {"key": "value"}],
            "object": {"a": 1, "b": 2}
        }
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

// Data type tests
UTEST(JsonParser_StringEscapes)
{
    // Given:
    std::string json = R"({
        "escaped": "\"\\\b\f\n\r\t",
        "unicode": "\u0041\u0042\u0043"
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_Numbers)
{
    // Given:
    std::string json = R"({
        "integer": 42,
        "negative": -17,
        "zero": 0,
        "float": 3.14159,
        "negative_float": -2.5,
        "scientific": 1.23e10,
        "negative_scientific": -4.56e-5
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_BooleanValues)
{
    // Given:
    std::string json = R"({
        "true": true,
        "false": false
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_NullValue)
{
    // Given:
    std::string json = R"({
        "null_value": null
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_LargeNumbers)
{
    // Given:
    std::string json = R"({
        "large": 9223372036854775807,
        "small": -9223372036854775808
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

// Test error handling
UTEST(JsonParser_TrailingContentError)
{
    // Given:
    std::string json = R"({"key": "value"} trailing content)";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Unexpected trailing content", e.what());
    }
}

UTEST(JsonParser_InvalidObjectMissingColon)
{
    // Given:
    std::string json = R"({"key" "value"})";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Expected colon between object key and value", e.what());
    }
}

UTEST(JsonParser_InvalidObjectMissingComma)
{
    // Given:
    std::string json = R"({"key1": "value1" "key2": "value2"})";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Expected object separator: ',' or '}'", e.what());
    }
}

UTEST(JsonParser_InvalidObjectMissingObjectEnd)
{
    // Given:
    std::string json = R"({"key1": "value1")";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Expected object separator: ',' or '}'", e.what());
    }
}

UTEST(JsonParser_InvalidArrayMissingEnd)
{
    // Given:
    std::string json = R"(["a", "b")";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Expected array separator: ',' or ']'", e.what());
    }
}

UTEST(JsonParser_InvalidObjectMissingCommaAfterArray)
{
    // Given:
    std::string json = R"({"array": [] "key1": "value1"})";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Expected object separator: ',' or '}'", e.what());
    }
}

UTEST(JsonParser_EmptyString)
{
    // Given:
    std::string json = "";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then: Should throw error for empty input
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Unexpected token in value", e.what());
    }
}

UTEST(JsonParser_WhitespaceOnly)
{
    // Given:
    std::string json = "   \n\t  ";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then: Should throw error for whitespace-only input
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Unexpected token in value", e.what());
    }
}

// Tests for JSON5e specific dialect features
UTEST(JsonParser_Json5e)
{
    // Given:
    std::string json5e = R"({
        name: test, // comment
        array: [34, 5.3,,], /* multiline comment with : special {characters} */
        empty array: [],
        array with empty: [,],
        array with trailing comma: [34, 5.3,],
        value: 42,
        empty: {},
        enabled: true,
        nothing: null,
    })";
    JsonParser parser(json5e);
    auto expected = nlohmann::json::parse(R"({
        "name": "test",
        "array": [34, 5.3, {}],
        "empty array": [],
        "array with empty": [{}],
        "array with trailing comma": [34, 5.3],
        "value": 42,
        "empty": {},
        "enabled": true,
        "nothing": null
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_TrailingCommaInObject)
{
    // Given:
    std::string json = R"({
        "key1": "value1",
        "key2": "value2",
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "key1": "value1",
        "key2": "value2"
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_TrailingCommaInArray)
{
    // Given:
    std::string json = "[1, 2, 3, 4,]";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse("[1, 2, 3, 4]");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_EmptyArrayObjects)
{
    // Given:
    std::string json = "[1, , 2, , 3]";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse("[1, {}, 2, {}, 3]");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_EmptyArrayObjectsOnly)
{
    // Given:
    std::string json = "[,,,]";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse("[{}, {}, {}]");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

// Complex nested structures
UTEST(JsonParser_DeepNesting)
{
    // Given:
    std::string json = R"({
        "level1": {
            "level2": {
                "level3": {
                    "level4": {
                        "level5": "deep"
                    }
                }
            }
        }
    })";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_MixedArrayTypes)
{
    // Given:
    std::string json = R"([1, "string", true, null, {"key": "value"}, [1, 2, 3]])";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(json);

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

// Helper function to create temporary test files
class TempJsonFile {
public:
    TempJsonFile(const std::string& filename, const std::string& content)
            : m_path(filename)
    {
        std::ofstream file(m_path);
        file << content;
    }

    ~TempJsonFile() {
        std::error_code ec;
        std::filesystem::remove(m_path, ec);
    }

private:
    std::filesystem::path m_path;
};

// Import files
UTEST(JsonParser_ImportBasic)
{
    // Given:
    TempJsonFile importedFile("import_basic.json", R"({
        "imported": true,
        "value": 42
    })");

    std::string json = R"({
        "local": "test",
        "data": @import import_basic.json
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "local": "test",
        "data": {
            "imported": true,
            "value": 42
        }
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportRelativePath)
{
    // Setup:
    std::filesystem::create_directory("test_imports");

    // Given:
    TempJsonFile importedFile("test_imports/relative.json", R"({
        "relative": "works"
    })");

    std::string json = R"({
        "main": "value",
        "imported": @import "test_imports/relative.json"
    })";

    JsonParser parser(json, std::filesystem::current_path()/"test.json");
    auto expected = nlohmann::json::parse(R"({
        "main": "value",
        "imported": {
            "relative": "works"
        }
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());

    // Tear down:
    std::filesystem::remove_all("test_imports");
}

UTEST(JsonParser_ImportNested)
{
    // Given:
    TempJsonFile innerFile("inner.json", R"({
        "inner": "data",
        "number": 99
    })");

    TempJsonFile outerFile("outer.json",
        "{ \"outer_data\": @import \"inner.json\", \"extra\": true }");

    std::string json = R"({
        "root": @import outer.json
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "root": {
            "outer_data": {
                "inner": "data",
                "number": 99
            },
            "extra": true
        }
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportCircular)
{
    // Given:
    TempJsonFile fileA("circular_a.json",
        "{ \"a\": @import \"circular_b.json\" }");
    TempJsonFile fileB("circular_b.json",
        "{ \"b\": @import \"circular_a.json\" }");

    std::string json = "@import circular_a.json";
    JsonParser parser(json);

    // When:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("circular_b.json: Circular import detected: circular_a.json", e.what());
    }
}

UTEST(JsonParser_ImportSelfCircular)
{
    // Given:
    TempJsonFile selfFile("self_circular.json",
        "{ \"self\": @import \"self_circular.json\" }");

    std::string json = "@import \"self_circular.json\"";
    JsonParser parser(json);

    // When & Then:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected self-circular import error");
    } catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("self_circular.json: Circular import detected: self_circular.json", e.what());
    }
}

UTEST(JsonParser_ImportMissingFile)
{
    // Given:
    std::string json = R"({
        "data": @import "nonexistent_file_12345.json"
    })";
    JsonParser parser(json);

    // When & Then:
    try {
        (void)parser.parseDocument<nlohmann::json>();
        UTEST_FAIL("Expected missing file error");
    } catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Cannot open import: nonexistent_file_12345.json", e.what());
    }
}

UTEST(JsonParser_ImportInObjectWithTrailingComma)
{
    // Given:
    TempJsonFile importedFile("import_trailing.json", R"({
        "imported_value": 123
    })");

    std::string json = R"({
        first: 1,
        second: @import import_trailing.json,
        third: 3,
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "first": 1,
        "second": {
            "imported_value": 123
        },
        "third": 3
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportInArray)
{
    // Given:
    TempJsonFile importedFile("import_array.json", R"(["a", "b", "c"])");

    std::string json = R"({
        "items": [
            1,
            @import import_array.json,
            2
        ]
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "items": [1, ["a", "b", "c"], 2]
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportComplexStructure)
{
    // Given:
    TempJsonFile configFile("config.json", R"({
        "database": {
            "host": "localhost",
            "port": 5432
        }
    })");

    TempJsonFile secretsFile("secrets.json", R"({
        "password": "secret123"
    })");

    std::string json = R"({
        app: "test",
        config: @import config.json,
        secrets: @import secrets.json,
        status: "active"
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "app": "test",
        "config": {
            "database": {
                "host": "localhost",
                "port": 5432
            }
        },
        "secrets": {
            "password": "secret123"
        },
        "status": "active"
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportAbsolutePath)
{
    // Given:
    TempJsonFile absoluteFile("absolute_test.json", R"({
        "message": "This is from an absolute path"
    })");

    std::string absolutePath = std::filesystem::absolute("absolute_test.json").string();
    std::string json = "@import \"" + absolutePath + "\"";
    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "message": "This is from an absolute path"
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportWithCustomSourcePath)
{
    // Setup:
    std::filesystem::create_directory("test_imports");

    // Given:
    TempJsonFile importedFile("test_imports/relative.json", R"({
        "relative": "works"
    })");

    std::string json = R"({
        "main": "value",
        "imported": @import "relative.json"
    })";

    JsonParser parser(json, "test_imports/test.json");
    auto expected = nlohmann::json::parse(R"({
        "main": "value",
        "imported": {
            "relative": "works"
        }
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());

    // Tear down:
    std::filesystem::remove_all("test_imports");
}

UTEST(JsonParser_ImportEmptyObject)
{
    // Given:
    TempJsonFile emptyFile("empty.json", "{}");

    std::string json = R"({
        data: @import empty.json,
        next: "value"
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "data": {},
        "next": "value"
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportEmptyArray)
{
    // Given:
    TempJsonFile emptyArrayFile("empty_array.json", "[]");

    std::string json = R"({
        items: @import empty_array.json
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "items": []
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(JsonParser_ImportInObject)
{
    // Given:
    TempJsonFile importedFile("import_object.json", R"({"a": "b", "c": "d"})");

    std::string json = R"({
        "a": "a",
        @import import_object.json,
        "e": "f"
    })";

    JsonParser parser(json);
    auto expected = nlohmann::json::parse(R"({
        "a": "a",
        "a": "b",
        "c": "d",
        "e": "f"
    })");

    // When:
    auto result = parser.parseDocument<nlohmann::json>();

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}
