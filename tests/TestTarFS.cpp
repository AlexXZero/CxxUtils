#include "UTest.hpp"
#include <CxxUtils/vfs/tarfs.h>
#include <CxxUtils/vfs/ifstream.h>

UTEST_SETUP(CreateTar)
{
    std::system("mkdir -p dir");
    std::system("echo \"Hello World!\" > dir/file1.txt");
    std::system("tar c dir > example.tar");
    std::system("rm -rf dir");
}

UTEST_TEARDOWN(RemoveTar)
{
    std::system("rm example.tar");
}

// reads dir/file1.txt placed in example.tar with expected content "Hello World!\n"
UTEST(TarFS)
{
    // Given:
    CxxUtils::vfs::mount<CxxUtils::TarFS>("tar", "example.tar");
    CxxUtils::ifstream f("tar/dir/file1.txt", std::ios::binary | std::ios::ate);

    // When:
    auto size = f.tellg();
    std::string str(size, '\0'); // construct string to stream size
    f.seekg(0);
    UTEST_ASSERT_TRUE(f.read(&str[0], size));

    // Then:
    UTEST_ASSERT_EQUAL(size, f.seekg(0, std::ios_base::end).tellg());
    UTEST_ASSERT_EQUAL_STRING("Hello World!\n", str);

    // Teardown:
    CxxUtils::vfs::umount("tar");
}
