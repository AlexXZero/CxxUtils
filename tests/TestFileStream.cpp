#include "UTest.hpp"
#include <CxxUtils/vfs/ifstream.h>
#include <type_traits>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstring> // std::strerror

static_assert(std::is_copy_constructible_v<CxxUtils::streambuf>);
static_assert(std::is_move_constructible_v<CxxUtils::streambuf>);
static_assert(std::is_copy_assignable_v<CxxUtils::streambuf>);
static_assert(std::is_move_assignable_v<CxxUtils::streambuf>);

static_assert(std::is_copy_constructible_v<CxxUtils::ifstream>);
static_assert(std::is_move_constructible_v<CxxUtils::ifstream>);
//static_assert(std::is_copy_assignable_v<CxxUtils::ifstream>);
//static_assert(std::is_move_assignable_v<CxxUtils::ifstream>);

static_assert(std::is_constructible_v<CxxUtils::ifstream, const char*>); // from filename
static_assert(std::is_constructible_v<CxxUtils::ifstream, std::string>); // from filename
static_assert(!std::is_constructible_v<CxxUtils::ifstream, std::ifstream&>); // not from std::ifstream lvalue
static_assert(std::is_constructible_v<CxxUtils::ifstream, std::ifstream&&>); // from std::ifstream rvalue
static_assert(std::is_constructible_v<CxxUtils::ifstream, std::shared_ptr<CxxUtils::istream>>); // from another istream


UTEST(ConstructFromIStream)
{
    // Given:
    std::istringstream ss("Hello, world!");

    // When:
    CxxUtils::ifstream ifstream(std::move(ss));

    // Then:
    char buf[6] = {0};
    UTEST_ASSERT_EQUAL(ifstream.pread(buf, 5, 0), 5); // Read 5 bytes
    UTEST_ASSERT_EQUAL_STRING(buf, "Hello");
}

UTEST(ConstructFromFilePath)
{
    // Given:
    const std::string testFile = "test_file.txt";
    std::ofstream ofs(testFile);
    ofs << "Test file content";
    ofs.close();

    // When:
    CxxUtils::ifstream ifstream(testFile);

    // Then:
    char buf[5] = {0};
    UTEST_ASSERT_EQUAL(ifstream.pread(buf, 4, 5), 4); // Read 4 bytes starting at offset 5
    UTEST_ASSERT_EQUAL_STRING(buf, "file");

    // Teardown:
    std::remove(testFile.c_str()); // Clean up
}

UTEST(CopyMoveConstructors)
{
    // Given:
    std::unique_ptr<CxxUtils::ifstream> ifstream;

    // When:
    {
        std::istringstream ss("Hello, world!"); // temporary std::istream object
        CxxUtils::ifstream ifstream1(std::move(ss)); // temporary CxxUtils::ifstream object
        CxxUtils::ifstream ifstream2(ifstream1); // copy
        CxxUtils::ifstream ifstream3(std::move(ifstream2)); // move
        auto ifstream4 = std::make_unique<CxxUtils::ifstream>(ifstream3); // copy
        ifstream = std::make_unique<CxxUtils::ifstream>(std::move(*ifstream4)); // move
    }

    // Then:
    char buf[6] = {0};
    UTEST_ASSERT_EQUAL(ifstream->pread(buf, 5, 7), 5); // Read 5 bytes starting at offset 7
    UTEST_ASSERT_EQUAL_STRING(buf, "world");
}

UTEST(UnwrapStream)
{
    // Given: create a base stream and wrap it multiple times
    std::istringstream baseStream("Multi-level unwrapping test.");
    auto baseIfstream = std::make_shared<CxxUtils::ifstream>(std::move(baseStream));
    auto wrappedIfstream1 = std::make_shared<CxxUtils::ifstream>(baseIfstream);
    auto wrappedIfstream2 = std::make_shared<CxxUtils::ifstream>(wrappedIfstream1);

    // Create an optimized ifstream that should unwrap to the base stream
    CxxUtils::ifstream unwrappedIfstream(wrappedIfstream2);

    // Then:
    char buf[7] = {0};
    UTEST_ASSERT_EQUAL(unwrappedIfstream.pread(buf, 6, 12), 6); // Read 6 bytes starting at offset 12
    UTEST_ASSERT_EQUAL_STRING(buf, "unwrap");
}

UTEST(PreadOutOfBounds)
{
    // Given:
    std::istringstream ss("Short");
    CxxUtils::ifstream ifstream(std::move(ss));

    // When:
    char buf[10] = {0};
    auto count = ifstream.pread(buf, 10, 0);

    // Then:
    UTEST_ASSERT_EQUAL(count, 5); // Read at most 10 bytes, but only 5 available
    UTEST_ASSERT_EQUAL_STRING(buf, "Short");

    UTEST_ASSERT_EQUAL(ifstream.pread(buf, 10, 100), -1); // Offset out of bounds
}

UTEST(StreamSize)
{
    // Given:
    std::istringstream ss("123456789");
    CxxUtils::ifstream ifstream(std::move(ss));

    // When:
    auto streamSize = ifstream.size();

    // Then:
    UTEST_ASSERT_EQUAL(streamSize, 9); // Size of the stream
}

UTEST(ThreadSafety)
{
    // Given:
    std::istringstream ss("Concurrent access test");
    CxxUtils::ifstream ifstream(std::move(ss));

    auto worker = [&ifstream](std::streampos offset, std::streamsize count) {
        char buf[10] = {0};
        ifstream.pread(buf, count, offset);
    };

    // When:
    std::thread t1(worker, 0, 8); // "Concurre"
    std::thread t2(worker, 8, 8); // "nt acces"

    // Then:
    t1.join();
    t2.join();
    UTEST_ASSERT_TRUE(true); // If no crashes or deadlocks occur
}

UTEST(ConstructWithNonExistentFile)
{
    // Given:
    const std::string nonExistentFile = "non_existent.txt";

    // When:
    try {
        CxxUtils::ifstream ifstream(nonExistentFile);
        UTEST_ASSERT_FALSE("Expected exception for non existent file path");
    }

    // Then:
    catch (std::ios_base::failure& e) {
        std::string expectedExceptionMessage = "Failed to open file: " + nonExistentFile + ": " + std::strerror(ENOENT);
        UTEST_ASSERT_EQUAL_STRING(expectedExceptionMessage, e.what());
    }
}

UTEST(ReadBeyondEOF)
{
    // Given:
    const std::string testFile = "test_file.txt";
    std::ofstream ofs(testFile);
    ofs << "Short text";
    ofs.close();

    CxxUtils::ifstream ifstream(testFile);

    // When:
    char buf[20] = {0};
    ifstream.seekg(0, std::ios::end);
    std::streamsize count = ifstream.read(buf, 20).gcount();

    // Then:
    UTEST_ASSERT_EQUAL(count, 0);
    UTEST_ASSERT_EQUAL_STRING(buf, ""); // Buffer should remain unchanged
    UTEST_ASSERT_TRUE(ifstream.eof());

    // Teardown:
    std::remove(testFile.c_str());
}

UTEST(ReadPartial)
{
    // Given:
    const std::string testFile = "test_file.txt";
    std::ofstream ofs(testFile);
    ofs << "Partial content";
    ofs.close();

    CxxUtils::ifstream ifstream(testFile);

    // When:
    char buf[20] = {0};
    std::streamsize count = ifstream.read(buf, 20).gcount();

    // Then: reading more than file size should return only available bytes
    UTEST_ASSERT_EQUAL(count, 15); // Only 15 characters in the file
    UTEST_ASSERT_EQUAL_STRING(buf, "Partial content");
    UTEST_ASSERT_TRUE(ifstream.eof());

    // Teardown:
    std::remove(testFile.c_str());
}

UTEST(ReadFromEmptyFile)
{
    // Given:
    const std::string emptyFile = "empty_file.txt";
    std::ofstream ofs(emptyFile);
    ofs.close();

    // When:
    char buf[10] = {0};
    CxxUtils::ifstream ifstream(emptyFile);
    std::streamsize count = ifstream.read(buf, 10).gcount();

    // Then:
    UTEST_ASSERT_EQUAL(count, 0); // No data to read
    UTEST_ASSERT_TRUE(ifstream.eof());

    // Teardown:
    std::remove(emptyFile.c_str());
}

UTEST(CheckBadState)
{
    // Given:
    std::istringstream ss("Some test content");
    CxxUtils::ifstream ifstream(std::move(ss));

    // When:
    ifstream.setstate(std::ios::badbit); // Simulate a bad stream state

    // Then:
    UTEST_ASSERT_TRUE(ifstream.bad());
    UTEST_ASSERT_FALSE(ifstream.good());
    try { ifstream.read(nullptr, 1); } catch (std::ios_base::failure&) {} // Should throw on read in bad state
}

UTEST(SeekInvalidPosition)
{
    // Given:
    std::istringstream ss("Seek test content");
    CxxUtils::ifstream ifstream(std::move(ss));

    // When:
    ifstream.seekg(1000); // Seek to an invalid position

    // Then:
    UTEST_ASSERT_TRUE(ifstream.fail()); // Stream should be in fail state
    UTEST_ASSERT_FALSE(ifstream.eof());
}

UTEST(CheckExceptionsEnabled)
{
    // Given:
    std::istringstream ss("Seek test content");
    CxxUtils::ifstream ifstream(std::move(ss));
    ifstream.exceptions(std::ios::failbit | std::ios::badbit); // Enable exceptions

    // When:
    try {
        ifstream.seekg(1000); // Seek to an invalid position
        UTEST_ASSERT_FALSE("Expected exception for invalid seek position");
    }

    // Then:
    catch (const std::ios_base::failure& e) {
        UTEST_ASSERT_TRUE(ifstream.fail()); // Stream should be in fail state
        UTEST_ASSERT_FALSE(ifstream.eof());
    }
}

UTEST(SeekWithNegativeOffset)
{
    // Given:
    std::istringstream ss("Seek test content");
    CxxUtils::ifstream ifstream(std::move(ss));
    ifstream.exceptions(std::ios::failbit | std::ios::badbit); // Enable exceptions

    // When:
    try {
        ifstream.seekg(-1); // Seek to an invalid position
        UTEST_ASSERT_FALSE("Expected exception for invalid seek position");
    }

    // Then:
    catch (std::ios_base::failure&) {
        UTEST_ASSERT_TRUE(ifstream.fail()); // Stream should be in fail state
        UTEST_ASSERT_FALSE(ifstream.eof());
    }
}
