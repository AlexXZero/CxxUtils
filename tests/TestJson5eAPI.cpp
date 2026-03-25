#include "UTest.hpp"
#include <CxxUtils/json5e.h>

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

UTEST(BasicJsonFromString)
{
    // Given:
    std::string jsonString = R"({
        "name": "test",
        "array": [34, 5.3],
        "value": 42,
        "enabled": true,
        "nothing": null
    })";
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(jsonString);

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromStringView)
{
    // Given:
    std::string jsonString = R"({"key": 123})";
    std::string_view view(jsonString);
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(view);

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromCString)
{
    // Given:
    const char* jsonString = R"({"key": "value"})";
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(jsonString);

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromCharPointer)
{
    // Given:
    char jsonString[] = R"({"num": 42})";
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(jsonString);

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromIteratorPair_String)
{
    // Given:
    std::string jsonString = R"({"a": 1, "b": 2})";
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(jsonString.begin(), jsonString.end());

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromIteratorPair_Vector)
{
    // Given:
    std::string jsonString = R"({"x": true})";
    std::vector<char> buffer(jsonString.begin(), jsonString.end());
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(buffer.begin(), buffer.end());

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(EmptyIteratorRange)
{
    // Given:
    std::string jsonString = "";

    // When:
    try {
        (void)CxxUtils::json5e::parse(jsonString.begin(), jsonString.end());
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const CxxUtils::json5e::ParseError& e) {
        UTEST_ASSERT_EQUAL_STRING("Unexpected token in value", e.what());
    }
}

UTEST(BasicJsonFromVector)
{
    // Given:
    std::string jsonString = R"({"vec": [1,2,3]})";
    std::vector<char> buffer(jsonString.begin(), jsonString.end());
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(buffer);

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromArray)
{
    // Given:
    const char jsonString[] = R"({"arr": [1,2]})";
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(jsonString);

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromNullptr)
{
    // Given:
    const char* jsonString = nullptr;

    // When:
    try {
        (void)CxxUtils::json5e::parse(jsonString);
        UTEST_FAIL("Expected ParseError was not thrown");
    }

    // Then:
    catch (const std::exception& e) {
        UTEST_ASSERT_EQUAL_STRING("null pointer input", e.what());
    }
}

UTEST(BasicJsonFromStream)
{
    // Given:
    std::string jsonString = R"({
        "name": "test",
        "array": [34, 5.3],
        "value": 42,
        "enabled": true,
        "nothing": null
    })";
    TempJsonFile streamFile("stream.json", jsonString);
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    std::ifstream file("stream.json");
    auto result = CxxUtils::json5e::parse(file);

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromFilePath)
{
    // Given:
    std::string jsonString = R"({
        "name": "test",
        "array": [34, 5.3],
        "value": 42,
        "enabled": true,
        "nothing": null
    })";
    TempJsonFile streamFile("stream.json", jsonString);
    auto expected = nlohmann::json::parse(jsonString);

    // When:
    auto result = CxxUtils::json5e::parse(std::filesystem::path("stream.json"));

    // Then:
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}

UTEST(BasicJsonFromFILE)
{
    // Given:
    std::string jsonString = R"({"file": true})";
    TempJsonFile tmp("file.json", jsonString);
    auto expected = nlohmann::json::parse(jsonString);

    FILE* f = std::fopen("file.json", "rb");

    // When:
    auto result = CxxUtils::json5e::parse(f);

    // Then:
    std::fclose(f);
    UTEST_ASSERT_EQUAL(expected.dump(), result.dump());
}
