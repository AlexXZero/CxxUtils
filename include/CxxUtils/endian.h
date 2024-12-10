#ifndef CXX_UTILS_ENDIAN_H
#define CXX_UTILS_ENDIAN_H

#include <type_traits>
#include <cstdint>

namespace CxxUtils {

// C++20 provides the same enum in <bit> header
enum class endian
{
#if defined(_MSC_VER) && !defined(__clang__)
    little = 0,
    big    = 1,
    native = little
#else
    little = __ORDER_LITTLE_ENDIAN__,
    big    = __ORDER_BIG_ENDIAN__,
    native = __BYTE_ORDER__
#endif
};

// C++23 provides the same enum in <bit> header
template<typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
constexpr T byteswap(T value) noexcept
{
    static_assert(std::has_unique_object_representations_v<T>, "T may not have padding bits");

    if constexpr (sizeof(T) == 1) {
        return value;
    } else if constexpr (sizeof(T) == 2) {
        return static_cast<T>((value >> 8) | (value << 8));
    } else if constexpr (sizeof(T) == 4) {
        return static_cast<T>(((value & 0x000000FF) << 24) |
                              ((value & 0x0000FF00) << 8)  |
                              ((value & 0x00FF0000) >> 8)  |
                              ((value & 0xFF000000) >> 24));
    } else if constexpr (sizeof(T) == 8) {
        return static_cast<T>(((value & 0x00000000000000FF) << 56) |
                              ((value & 0x000000000000FF00) << 40) |
                              ((value & 0x0000000000FF0000) << 24) |
                              ((value & 0x00000000FF000000) << 8)  |
                              ((value & 0x000000FF00000000) >> 8)  |
                              ((value & 0x0000FF0000000000) >> 24) |
                              ((value & 0x00FF000000000000) >> 40) |
                              ((value & 0xFF00000000000000) >> 56));
    } else {
        static_assert(sizeof(T) <= 8, "Unsupported integral type size for byteswap");
        return value; // This will never be reached due to static_assert
    }
}

template<endian Source, endian Target, typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
constexpr T convert_endian(T value) noexcept {
    if constexpr (Source != Target) {
        return byteswap(value);
    } else {
        return value;
    }
}

template<typename T>
constexpr T htobe(T value) { return convert_endian<endian::native, endian::big>(value); }

template<typename T>
constexpr T htole(T value) { return convert_endian<endian::native, endian::little>(value); }

template<typename T>
constexpr T betoh(T value) { return convert_endian<endian::big, endian::native>(value); }

template<typename T>
constexpr T letoh(T value) { return convert_endian<endian::little, endian::native>(value); }


// Ensure compatibility with platforms that already define byte-order conversion macros
// This code provides our own implementations of byte-order conversion functions (beXtoh, leXtoh)
// if they are not already defined by the platform.
#if defined(be16toh) || defined(le16toh) || defined(be32toh) || defined(le32toh) || defined(be64toh) || defined(le64toh)
constexpr std::uint16_t htobe16(std::uint16_t hostBits)         { return htobe(hostBits); }
constexpr std::uint16_t htole16(std::uint16_t hostBits)         { return htole(hostBits); }

constexpr std::uint32_t htobe32(std::uint32_t hostBits)         { return htobe(hostBits); }
constexpr std::uint32_t htole32(std::uint32_t hostBits)         { return htole(hostBits); }

constexpr std::uint64_t htobe64(std::uint64_t hostBits)         { return htobe(hostBits); }
constexpr std::uint64_t htole64(std::uint64_t hostBits)         { return htole(hostBits); }
#else
constexpr std::uint16_t htobe16(std::uint16_t hostBits)         { return htobe(hostBits); }
constexpr std::uint16_t htole16(std::uint16_t hostBits)         { return htole(hostBits); }
constexpr std::uint16_t be16toh(std::uint16_t bigEndianBits)    { return betoh(bigEndianBits); }
constexpr std::uint16_t le16toh(std::uint16_t littleEndianBits) { return letoh(littleEndianBits); }

constexpr std::uint32_t htobe32(std::uint32_t hostBits)         { return htobe(hostBits); }
constexpr std::uint32_t htole32(std::uint32_t hostBits)         { return htole(hostBits); }
constexpr std::uint32_t be32toh(std::uint32_t bigEndianBits)    { return betoh(bigEndianBits); }
constexpr std::uint32_t le32toh(std::uint32_t littleEndianBits) { return letoh(littleEndianBits); }

constexpr std::uint64_t htobe64(std::uint64_t hostBits)         { return htobe(hostBits); }
constexpr std::uint64_t htole64(std::uint64_t hostBits)         { return htole(hostBits); }
constexpr std::uint64_t be64toh(std::uint64_t bigEndianBits)    { return betoh(bigEndianBits); }
constexpr std::uint64_t le64toh(std::uint64_t littleEndianBits) { return letoh(littleEndianBits); }
#endif

}

#endif /* CXX_UTILS_ENDIAN_H */
