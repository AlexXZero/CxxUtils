#include "UTest.hpp"
#include <CxxUtils/endian.h>

// Test compile time values
static_assert(CxxUtils::endian::native == CxxUtils::endian::little);

static_assert(CxxUtils::htobe16(0x1234) == 0x3412);
static_assert(CxxUtils::htobe32(0x12345678) == 0x78563412);
static_assert(CxxUtils::htobe64(0x123456789ABCDEF0) == 0xF0DEBC9A78563412);
static_assert(CxxUtils::be16toh(0x3412) == 0x1234);
static_assert(CxxUtils::be32toh(0x78563412) == 0x12345678);
static_assert(CxxUtils::be64toh(0xF0DEBC9A78563412) == 0x123456789ABCDEF0);

static_assert(CxxUtils::htole16(0x1234) == 0x1234);
static_assert(CxxUtils::htole32(0x12345678) == 0x12345678);
static_assert(CxxUtils::htole64(0x123456789ABCDEF0) == 0x123456789ABCDEF0);
static_assert(CxxUtils::le16toh(0x3412) == 0x3412);
static_assert(CxxUtils::le32toh(0x78563412) == 0x78563412);
static_assert(CxxUtils::le64toh(0xF0DEBC9A78563412) == 0xF0DEBC9A78563412);

UTEST(EndianConversion)
{
    // Given: runtime value
    const uintptr_t addr = reinterpret_cast<uintptr_t>(TestEndianConversion);

    // Then:
    UTEST_ASSERT_EQUAL(addr, CxxUtils::htole(addr));
    UTEST_ASSERT_EQUAL(CxxUtils::byteswap(addr), CxxUtils::htobe(addr));
}
