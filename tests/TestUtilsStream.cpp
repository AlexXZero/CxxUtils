#include "UTest.hpp"
#include <CxxUtils/vfs/utils.h>
#include <CxxUtils/vfs/ifstream.h>

UTEST(SharedStdStreamFromUniquePtr)
{
    // Given:
    auto stream = std::make_unique<std::istringstream>("Sample text");

    // When:
    CxxUtils::SharedStdStream sharedStream(std::move(stream));

    // Then:
    char buf[7] = {};
    UTEST_ASSERT_EQUAL(std::streamsize(sizeof(buf) - 1), sharedStream.pread(buf, sizeof(buf) - 1, 0));
    UTEST_ASSERT_EQUAL_STRING("Sample", buf);
}

UTEST(RamStreamConstructWithRawBuffer)
{
    // Given:
    const char data[] = "Hello, world!";

    // When:
    CxxUtils::RamStream stream(data, sizeof(data) - 1); // Exclude null terminator

    // Then:
    UTEST_ASSERT_EQUAL(std::streamsize(sizeof(data) - 1), stream.size());
}

UTEST(RamStreamConstructWithContainer)
{
    // Given:
    std::vector<char> data{'H', 'e', 'l', 'l', 'o'};

    // When:
    CxxUtils::RamStream stream(data);

    // Then:
    UTEST_ASSERT_EQUAL(std::streamoff(data.size()), stream.size());
}

UTEST(RamStreamReadWithinBounds)
{
    // Given:
    const char data[] = "Test buffer";
    CxxUtils::RamStream stream(data, sizeof(data) - 1);

    // When:
    char buf[5] = {};
    std::streamsize bytesRead = stream.pread(buf, sizeof(buf) - 1, 0);

    // Then:
    UTEST_ASSERT_EQUAL(std::streamsize(sizeof(buf) - 1), bytesRead);
    UTEST_ASSERT_EQUAL_STRING("Test", buf);
}

UTEST(RamStreamReadBeyondBounds)
{
    // Given:
    std::vector<char> data{'S', 'h', 'o', 'r', 't'};
    CxxUtils::RamStream stream(data);

    // When:
    char buf[10] = {};
    std::streamsize bytesRead = stream.pread(buf, sizeof(buf) - 1, 0);

    // Then:
    UTEST_ASSERT_EQUAL(std::streamsize(data.size()), bytesRead);
    UTEST_ASSERT_EQUAL_STRING("Short", buf);
}

UTEST(PartStreamConstructValid)
{
    // Given:
    const char data[] = "Hello, PartStream!";
    CxxUtils::RamStream ramStream(data, sizeof(data) - 1); // Exclude null terminator

    // When:
    std::shared_ptr<CxxUtils::istream> stream = std::make_shared<CxxUtils::RamStream>(ramStream);
    CxxUtils::PartStream partStream(stream, 7, 10); // Extract "PartStream"

    // Then:
    UTEST_ASSERT_EQUAL(10, partStream.size());
}

UTEST(PartStreamReadWithinBounds)
{
    // Given:
    const char data[] = "Example test data.";
    CxxUtils::RamStream ramStream(data, sizeof(data) - 1); // Exclude null terminator
    std::shared_ptr<CxxUtils::istream> stream = std::make_shared<CxxUtils::RamStream>(ramStream);
    CxxUtils::PartStream partStream(stream, 8, 4); // Extract "test"

    // When:
    char buf[5] = {};
    std::streamsize bytesRead = partStream.pread(buf, sizeof(buf) - 1, 0);

    // Then:
    UTEST_ASSERT_EQUAL(std::streamsize(sizeof(buf) - 1), bytesRead);
    UTEST_ASSERT_EQUAL_STRING("test", buf);
}

UTEST(PartStreamReadBeyondBounds)
{
    // Given:
    const char data[] = "Boundary test!";
    CxxUtils::RamStream ramStream(data, sizeof(data) - 1); // Exclude null terminator
    std::shared_ptr<CxxUtils::istream> stream = std::make_shared<CxxUtils::RamStream>(ramStream);
    CxxUtils::PartStream partStream(stream, 9, 5); // Extract "test!"

    // When:
    char buf[10] = {};
    std::streamsize bytesRead = partStream.pread(buf, sizeof(buf) - 1, 0); // Request 9 bytes

    // Then:
    UTEST_ASSERT_EQUAL(5, bytesRead);
    UTEST_ASSERT_EQUAL_STRING("test!", buf);
}

UTEST(PartStreamOffsetRead)
{
    // Given:
    const char data[] = "Offset test case.";
    CxxUtils::RamStream ramStream(data, sizeof(data) - 1); // Exclude null terminator
    std::shared_ptr<CxxUtils::istream> stream = std::make_shared<CxxUtils::RamStream>(ramStream);
    CxxUtils::PartStream partStream(stream, 7, 9); // Extract "test case"

    // When:
    char buf[5] = {};
    std::streamsize bytesRead = partStream.pread(buf, sizeof(buf) - 1, 5); // Read "case"

    // Then:
    UTEST_ASSERT_EQUAL(std::streamsize(sizeof(buf) - 1), bytesRead);
    UTEST_ASSERT_EQUAL_STRING("case", buf);
}

// TODO: review pread with empty buffer behavior should it return 0 or -1?
UTEST(PartStreamEmpty)
{
    // Given:
    const char data[] = "Non-empty buffer";
    CxxUtils::RamStream ramStream(data, sizeof(data) - 1); // Exclude null terminator
    std::shared_ptr<CxxUtils::istream> stream = std::make_shared<CxxUtils::RamStream>(ramStream);
    CxxUtils::PartStream partStream(stream, 5, 0); // Empty range

    // When:
    char buf[5] = {};
    std::streamsize bytesRead = partStream.pread(buf, sizeof(buf) - 1, 0);

    // Then:
    UTEST_ASSERT_EQUAL(std::streamsize(-1), bytesRead);
}

UTEST(PartStreamNested)
{
    // Given:
    const char data[] = "Offset test case.";
    CxxUtils::RamStream ramStream(data, sizeof(data) - 1); // Exclude null terminator
    std::shared_ptr<CxxUtils::istream> wrappedStream1 = std::make_shared<CxxUtils::RamStream>(ramStream);
    std::shared_ptr<CxxUtils::istream> wrappedStream2 = std::make_shared<CxxUtils::PartStream>(wrappedStream1, 3, 9); // Extract "set test case"
    CxxUtils::PartStream partStream(wrappedStream2, 4, 4); // Extract "test"

    // When:
    char buf[10] = {};
    std::streamsize bytesRead = partStream.pread(buf, sizeof(buf) - 1, 1); // Read "est"

    // Then:
    UTEST_ASSERT_EQUAL(std::streamsize(3), bytesRead);
    UTEST_ASSERT_EQUAL_STRING("est", buf);
}
