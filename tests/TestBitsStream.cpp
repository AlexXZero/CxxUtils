#include "UTest.hpp"
#include <CxxUtils/vfs/bitstream.h>
#include <cstring> // std::strerror

UTEST(ConstructFromIStream)
{
    // Given:
    std::istringstream ss("\xAB\xCD");

    // When:
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // Then:
    // No assertions for construction; this test ensures no exceptions are thrown.
}

UTEST(ReadOrderLSB2MSB)
{
    // Given:
    std::istringstream ss("\x01"); // 0x01 = 00000001 (MSB <- LSB)
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // When:
    auto lsb = bitsStream.ReadBits(1);
    (void)bitsStream.ReadBits(6); // skip intermidiate bits
    auto msb = bitsStream.ReadBits(1);

    // Then:
    UTEST_ASSERT_EQUAL(1u, lsb);
    UTEST_ASSERT_EQUAL(0u, msb);
}

UTEST(ReadBitsSingleByte)
{
    // Given:
    std::istringstream ss("\xAB"); // 0xAB = 10101011
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // When:
    std::uint32_t firstBits = bitsStream.ReadBits(4);
    std::uint32_t secondBits = bitsStream.ReadBits(4);

    // Then:
    UTEST_ASSERT_EQUAL_HEX(0xBu, firstBits); // 1011
    UTEST_ASSERT_EQUAL_HEX(0xAu, secondBits); // 1010
}

UTEST(ReadBitsAcrossBytes)
{
    // Given:
    std::istringstream ss("\xAB\xCD"); // 0xCD = 11001101,  0xAB = 10101011 (MSB <- LSB)
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // When:
    std::uint32_t firstBits = bitsStream.ReadBits(12);
    std::uint32_t remainingBits = bitsStream.ReadBits(4);

    // Then:
    UTEST_ASSERT_EQUAL_HEX(0xABDu, firstBits); // 1101 1010 1011
    UTEST_ASSERT_EQUAL_HEX(0xCu, remainingBits); // 1100
}

UTEST(ReadLessThanAByte)
{
    // Given:
    std::istringstream ss("\xF0"); // 0xF0 = 11110000 (MSB <- LSB)
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // When:
    std::uint32_t bits = bitsStream.ReadBits(6);

    // Then:
    UTEST_ASSERT_EQUAL_HEX(0x30u, bits); // 110000
}

UTEST(ReadBitsMultipleBytes)
{
    // Given: multiple bytes: 0xEF = 11101111, 0xCD = 11001101, 0xAB = 10101011 (MSB <- LSB)
    std::istringstream ss("\xAB\xCD\xEF");
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // When: read 20 bits out of 24
    std::uint32_t bits = bitsStream.ReadBits(20);

    // Then:
    UTEST_ASSERT_EQUAL_HEX(0xABCDFu, bits); // 11111100110110101011
}

UTEST(ReadMoreThanAvailableBits)
{
    // Given:
    std::istringstream ss("\x01"); // 0x01 = 00000001
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);
    ifstream.exceptions(std::ios::failbit | std::ios::badbit); // Enable exceptions

    // When: attempt to read more bits than available
    try {
        [[maybe_unused]] std::uint32_t bits = bitsStream.ReadBits(16);
        UTEST_FAIL("Exception not thrown");
    }

    // Then:
    catch (std::ios_base::failure& e) {
        std::string expectedExceptionMessage = "basic_ios::clear: iostream error";
        UTEST_ASSERT_EQUAL_STRING(expectedExceptionMessage, e.what());
    }
}

UTEST(ReadZeroBits)
{
    // Given:
    std::istringstream ss("\xAB"); // 0xAB = 10101011
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // When: read 0 bits
    std::uint32_t bits = bitsStream.ReadBits(0);

    // Then: reading 0 bits should return 0
    UTEST_ASSERT_EQUAL_HEX(0x0u, bits);
}

#if 0 // checked using `assert()` inside `BitsStream::ReadBits`
UTEST(ReadExceedsBitLimit)
{
    // Given:
    std::istringstream ss("\xFF\xFF\xFF\xFF\xFF"); // All 40 bits are 1
    CxxUtils::ifstream ifstream(std::move(ss));
    CxxUtils::BitsStream bitsStream(ifstream);

    // When: attempt to read more than 32 bits
    try {
        bitsStream.ReadBits(33);
        UTEST_FAIL("Exception not thrown");
    }

    // Then:
    catch (const std::invalid_argument& e) {
        UTEST_ASSERT_EQUAL_STRING(e.what(), "Bit count exceeds 32");
    }
}
#endif
