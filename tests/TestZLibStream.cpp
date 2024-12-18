#include "UTest.hpp"
#include <CxxUtils/vfs/zlibstream.h>
#include <CxxUtils/vfs/utils.h>

UTEST(ZLibStream)
{
    // Given:
    const std::vector<std::uint8_t> cTestData = {
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0xDE, 0xAD, 0xBE, 0xEF,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,
        0x01, 0x02, 0x03, 0x04,
        0x00, 0x00, 0x00, 0x00,
    };
    const auto compressedData = CxxUtils::zlib::compress(cTestData, Z_BEST_COMPRESSION);
    const CxxUtils::RamStream stream(cTestData);

    // When:
    CxxUtils::ifstream zstream(std::make_shared<CxxUtils::ZLibStream>(stream));
    const auto readBytes = zstream.readVector<std::uint8_t>(zstream.size());


    // Then:
    UTEST_ASSERT_EQUAL(std::streamoff(cTestData.size()), zstream.size());
    UTEST_ASSERT_EQUAL_VECTOR(cTestData, readBytes);
}
