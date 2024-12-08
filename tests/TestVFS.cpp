#include "UTest.hpp"
#include <CxxUtils/vfs/vfs.h>
#include <CxxUtils/vfs/ifstream.h>
#include <unordered_map>
#include <cstring> // std::strerror

// Fake implementation of iFileSystem for unit testing
class FakeFileSystem final : public CxxUtils::iFileSystem {
public:
    FakeFileSystem(std::initializer_list<std::pair<std::string, std::string>> files) {
        for (const auto& file : files) {
            m_files[file.first] = file.second;
        }
    }

    std::shared_ptr<CxxUtils::istream> open(const std::filesystem::path& path, std::ios::openmode mode) final {
        auto it = m_files.find(path.string());
        if (it != m_files.end()) {
            return std::make_shared<CxxUtils::ifstream>(std::istringstream(it->second));
        }

        throw std::runtime_error("Fake file not found: " + path.string());
    }

    bool exists(const std::filesystem::path& path) const final {
        return m_files.find(path.string()) != m_files.end();
    }

private:
    std::unordered_map<std::string, std::string> m_files;
};

static const std::initializer_list<std::pair<std::string, std::string>> fakeStaticFiles {
    {"fake/path", "Static FS Fake file content" }
};
static CxxUtils::FileSystemRegistrar<FakeFileSystem> staticMountPoint("/static/mount/point", fakeStaticFiles);

UTEST(MountFilesystem)
{
    // Given: a not mounted fake filesystem with some content
    FakeFileSystem fs{ {"fake/path", "Fake file content" } };
    UTEST_ASSERT_FALSE(CxxUtils::vfs::exists("/mount/point/fake/path"));

    // When: we mount the filesystem
    CxxUtils::vfs::mount(fs, "/mount/point");

    // Then: the file should exist in the filesystem
    UTEST_ASSERT_TRUE(CxxUtils::vfs::exists("/mount/point/fake/path"));

    // Teardown:
    CxxUtils::vfs::umount("/mount/point");
}

UTEST(OpenFileFromMountedFilesystem)
{
    // Given: a fake filesystem with some content
    FakeFileSystem fs{ {"fake/path", "Fake file content" } };

    // When: we mount the filesystem and open a file from it
    CxxUtils::vfs::mount(fs, "/mount/point");
    CxxUtils::ifstream ifstream("/mount/point/fake/path", std::ios::in);

    // Then: we should successfully read the file content
    char buf[20] = {0};
    ifstream.read(buf, sizeof(buf) - 1);
    UTEST_ASSERT_EQUAL(ifstream.gcount(), 17);
    UTEST_ASSERT_EQUAL_STRING(buf, "Fake file content");

    // Teardown:
    CxxUtils::vfs::umount("/mount/point");
}

// Unit test for opening a file when it doesn't exist in the mounted filesystem
UTEST(OpenNonExistentFile)
{
    // Given: a fake filesystem that does not contain the file
    const std::string nonExistentFile = "non_existent.txt";
    FakeFileSystem fs{ {"fake/path", "Fake file content" } };

    // When: we mount the filesystem and try to open a non-existent file
    CxxUtils::vfs::mount(fs, "/mount/point");
    try {
        CxxUtils::ifstream ifstream("/mount/point/" + nonExistentFile, std::ios::in);
        UTEST_ASSERT_FALSE("Expected exception for non existent file path");
    }

    // Then: we should catch the exception
    catch (const std::ios_base::failure& e) {
        std::string expectedExceptionMessage = "Failed to open file: /mount/point/" + nonExistentFile + ": " + std::strerror(ENOENT);
        UTEST_ASSERT_EQUAL_STRING(expectedExceptionMessage, e.what());
    }

    // Teardown:
    CxxUtils::vfs::umount("/mount/point");
}

UTEST(UnmountFilesystem)
{
    // Given: a fake filesystem with some content
    FakeFileSystem fs{ {"fake/path", "Fake file content" } };

    // When: we mount the filesystem then umount it
    CxxUtils::vfs::mount(fs, "/mount/point");
    UTEST_ASSERT_TRUE(CxxUtils::vfs::exists("/mount/point/fake/path"));
    CxxUtils::vfs::umount("/mount/point");

    // Then: trying to open the file should throw an exception
    UTEST_ASSERT_FALSE(CxxUtils::vfs::exists("/mount/point/fake/path"));
    try {
        CxxUtils::ifstream ifstream("/mount/point/fake/path", std::ios::in);
        UTEST_ASSERT_FALSE("Expected exception for non existent file path");
    } catch (const std::ios_base::failure& e) {
        std::string expectedExceptionMessage = std::string("Failed to open file: /mount/point/fake/path: ") + std::strerror(ENOENT);
        UTEST_ASSERT_EQUAL_STRING(expectedExceptionMessage, e.what());
    }
}

UTEST(StaticMountedFileSystem)
{
    // Given: static mounted Filesystem
    UTEST_ASSERT_TRUE(CxxUtils::vfs::exists("/static/mount/point/fake/path"));

    // When: we mount the filesystem and open a file from it
    CxxUtils::ifstream ifstream("/static/mount/point/fake/path", std::ios::in);

    // Then: we should successfully read the file content
    char buf[30] = {0};
    ifstream.read(buf, sizeof(buf) - 1);
    UTEST_ASSERT_EQUAL(ifstream.gcount(), 27);
    UTEST_ASSERT_EQUAL_STRING(buf, "Static FS Fake file content");
}

UTEST(MountMultipleFilesystems)
{
    // Given: two fake filesystems
    FakeFileSystem fs1{ {"fake/path", "Content of fs1" } };
    FakeFileSystem fs2{ {"fake/path", "Content of fs2" } };

    // When: we mount both filesystems
    CxxUtils::vfs::mount(fs1, "/mnt/fs1");
    CxxUtils::vfs::mount(fs2, "/mnt/fs2");

    // Then: we should be able to open files from both filesystems
    CxxUtils::ifstream fs1Stream("/mnt/fs1/fake/path", std::ios::in);
    CxxUtils::ifstream fs2Stream("/mnt/fs2/fake/path", std::ios::in);

    char buf1[20] = {0};
    fs1Stream.read(buf1, sizeof(buf1));
    UTEST_ASSERT_EQUAL(fs1Stream.gcount(), 14);
    UTEST_ASSERT_EQUAL_STRING(buf1, "Content of fs1");

    char buf2[20] = {0};
    fs2Stream.read(buf2, sizeof(buf2));
    UTEST_ASSERT_EQUAL(fs2Stream.gcount(), 14);
    UTEST_ASSERT_EQUAL_STRING(buf2, "Content of fs2");

    // Teardown:
    CxxUtils::vfs::umount("/mnt/fs1");
    CxxUtils::vfs::umount("/mnt/fs2");
}

UTEST(OpenFileFromNativeFilesystem)
{
    // Given: a mounted fake filesystem with some content
    FakeFileSystem fs{ {"fake/path", "Fake file content" } };
    CxxUtils::vfs::mount(fs, "/mount/point");
    std::string content = "Native file content";
    std::ofstream("nativeFsFile.txt") << content;  // Creating a file in the native filesystem

    // When: open a file from native filesystem
    CxxUtils::ifstream ifstream("nativeFsFile.txt", std::ios::in);

    // Then: we should successfully read the file content
    char buf[20] = {0};
    ifstream.read(buf, sizeof(buf));
    UTEST_ASSERT_EQUAL(ifstream.gcount(), std::streamsize(content.size()));
    UTEST_ASSERT_EQUAL_STRING(buf, content.c_str());

    // Teardown:
    CxxUtils::vfs::umount("/mount/point");
    std::filesystem::remove("nativeFsFile.txt");
}

UTEST(FileSystemOverlapping)
{
    // Given: two fake filesystems with the same file paths
    FakeFileSystem fs1{ {"fake/path", "Original content of fs1"} };
    FakeFileSystem fs2{ {"fake/path", "Overlapping content of fs2"} };
    std::array<char, 30> buf;

    // When: mount the first filesystem
    CxxUtils::vfs::mount(fs1, "/mnt/fs");
    {
        // Then: open a file from the first filesystem
        CxxUtils::ifstream fsStream("/mnt/fs/fake/path", std::ios::in);
        buf.fill(0);
        fsStream.read(buf.data(), buf.size());
        UTEST_ASSERT_LESS(std::streamsize(buf.size()), fsStream.gcount());
        UTEST_ASSERT_EQUAL_STRING(buf.data(), "Original content of fs1");
    }

    // When: mount the second filesystem in the same mount point
    CxxUtils::vfs::mount(fs2, "/mnt/fs");
    {
        // Then: open a file from the second filesystem
        CxxUtils::ifstream fsStream("/mnt/fs/fake/path", std::ios::in);
        buf.fill(0);
        fsStream.read(buf.data(), buf.size());
        UTEST_ASSERT_LESS(std::streamsize(buf.size()), fsStream.gcount());
        UTEST_ASSERT_EQUAL_STRING(buf.data(), "Overlapping content of fs2");
    }

    // When: unmount the second filesystem
    CxxUtils::vfs::umount("/mnt/fs");
    {
        // Then: the file should now be from the first filesystem
        CxxUtils::ifstream fsStream("/mnt/fs/fake/path", std::ios::in);
        buf.fill(0);
        fsStream.read(buf.data(), buf.size());
        UTEST_ASSERT_LESS(std::streamsize(buf.size()), fsStream.gcount());
        UTEST_ASSERT_EQUAL_STRING(buf.data(), "Original content of fs1");
    }

    // Teardown:
    CxxUtils::vfs::umount("/mnt/fs");
}
