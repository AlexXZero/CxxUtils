#ifndef CXX_UTILS_VFS_BITSTREAM_H
#define CXX_UTILS_VFS_BITSTREAM_H

#include "ifstream.h"

namespace CxxUtils {

/**
 * @class BitsStream
 * @brief A utility class for bit-level reading from a byte stream.
 *
 * The BitsStream class provides functionality to read an arbitrary number of bits
 * from a standard input stream (e.g., std::ifstream). It is designed to allow bit-by-bit
 * extraction while maintaining alignment with the underlying byte stream. The class
 * does not take ownership of the stream, enabling continued use of the original
 * stream for subsequent byte-level operations.
 */
class BitsStream {
public:
    /**
     * @brief Constructs a BitsStream object.
     *
     * This constructor initializes the BitsStream with a reference to an input stream.
     * The input stream must remain valid for the lifetime of the BitsStream instance.
     *
     * @param reader A reference to the input stream from which bits will be read.
     */
    constexpr BitsStream(ifstream& reader) noexcept
            : m_reader(reader), m_lastByte(0), m_remainingBits(0) {}

    /**
     * @brief Reads a specified number of bits from the input stream.
     *
     * This method extracts the requested number of bits from the input stream.
     * Bits are read from the least significant bit (LSB) to the most significant
     * bit (MSB).
     *
     * If fewer than the requested number of bits are available in the current byte,
     * the method reads additional bytes from the stream as needed. The remaining
     * bits in a byte are tracked internally for subsequent read operations.
     *
     * @param count The number of bits to read (must be <= 32).
     * @return The value of the read bits as a 32-bit unsigned integer.
     * @throws std::ios_base::failure if the input stream encounters an error.
     */
    std::uint32_t ReadBits(std::uint8_t count) {
        constexpr std::uint8_t cBitsPerByte = 8;
        assert(count <= sizeof(std::uint32_t) * cBitsPerByte);

        // Check and read a new byte if no bits are left
        if (m_remainingBits == 0) {
            m_lastByte = m_reader.read<std::uint8_t>();
            m_remainingBits = cBitsPerByte;
        }

        // Read full bytes if possible
        std::uint32_t result = 0;
        while (count > m_remainingBits) {
            result |= std::uint32_t(m_lastByte) << (count - m_remainingBits);
            count -= m_remainingBits;
            m_lastByte = m_reader.read<std::uint8_t>();
            m_remainingBits = cBitsPerByte;
        }

        // Read the remaining bits from the current byte
        if (count > 0) {
            std::uint8_t mask = (1u << count) - 1u;
            result |= m_lastByte & mask;
            m_remainingBits -= count;
            m_lastByte >>= count;
        }

        return result;
    }

private:
    ifstream& m_reader;             ///< Reference to the input stream for byte-level reading.
    std::uint8_t m_lastByte;        ///< The last byte read from the input stream.
    std::uint8_t m_remainingBits;   ///< The number of unused bits remaining in the last byte.
};

}

#endif // CXX_UTILS_VFS_BITSTREAM_H
