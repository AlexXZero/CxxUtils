#ifndef CXX_UTILS_VFS_UTILS_H
#define CXX_UTILS_VFS_UTILS_H

#include "ifstream.h"
#include <memory>
#include <cassert>
#include <cstring> // std::memcpy

namespace CxxUtils {

/**
 * @class PartStream
 * @brief An input stream that reads from a subset of another input stream.
 *
 * This class implements the `CxxUtils::istream` interface and allows reading
 * from a specified part of another stream, defined by an offset and a size.
 */
class PartStream final : public istream {
public:
    PartStream(const ifstream& stream, std::streamoff offset, std::streamoff size)
            : PartStream(stream.shareUnderlineStream(), offset, size) {}

    PartStream(const PartStream& stream, std::streamoff offset, std::streamoff size)
            : PartStream(stream.m_stream, stream.m_offset + offset, size) {
        assert(offset + size <= stream.m_size);
    }

    PartStream(std::shared_ptr<istream> stream, std::streamoff offset, std::streamoff size)
            : m_stream(stream), m_offset(offset), m_size(size) {
        // Attempt to unwrap if `m_stream` is a `PartStream` (optimisation to avoid extra abstract layers)
        while (true) {
            assert(m_offset <= m_stream->size());
            assert(m_size <= m_stream->size() - m_offset);
            if (auto partStream = std::dynamic_pointer_cast<PartStream>(m_stream)) {
                // Merge offsets and reduce layers
                m_offset += partStream->m_offset;
                m_stream = partStream->m_stream;
                continue; // Re-check the new `m_stream`
            }
            if (auto inputFileStream = std::dynamic_pointer_cast<ifstream>(m_stream)) {
                // Flatten all `ifstream` layers
                while (auto nestedStream = std::dynamic_pointer_cast<ifstream>(inputFileStream->shareUnderlineStream())) {
                    inputFileStream = nestedStream;
                }
                // Check if the base stream is another `PartStream`
                if (auto partStream = std::dynamic_pointer_cast<PartStream>(inputFileStream->shareUnderlineStream())) {
                    m_offset += partStream->m_offset;
                    m_stream = partStream->m_stream;
                    continue; // Re-check the new `m_stream`
                }
            }
            break; // Exit if no further unwrapping is possible
        }
    }

    std::streamsize pread(void* buf, std::streamsize count, std::streamoff offset) const final {
        assert(buf != nullptr);
        assert(count > 0);
        assert(offset >= 0);

        count = std::min(count, std::max<std::streamoff>(-1, size() - offset));
        if (count <= 0) return -1;

        return m_stream->pread(buf, count, m_offset + offset);
    }

    std::streamoff size() const noexcept final { return m_size; }

private:
    std::shared_ptr<istream> m_stream;
    std::streamoff m_offset;
    std::streamoff m_size;
};

/**
 * @class RamStream
 * @brief A class for reading data from a memory buffer.
 *
 * This class implements the `CxxUtils::istream` interface to provide read access
 * to a memory buffer. It supports reading data from a buffer specified at
 * construction and ensures that reads do not exceed the bounds of the buffer.
 *
 * @note The class does not take ownership of the buffer, so it should not be
 *       destroyed while this class is using it.
 */
class RamStream final : public istream {
public:
    /**
     * @brief Constructs a `RamStream` with a raw memory buffer.
     * @param data Pointer to the memory buffer.
     * @param size Size of the memory buffer in bytes.
     */
    RamStream(const void* data, std::streamsize size)
        : m_data(data), m_size(size) { assert(m_data); }

    /**
     * @brief Constructs a `RamStream` with a container of bytes.
     * @tparam Container A container type that meets the requirements of a C++ ContiguousContainer.
     * @param data Container holding the bytes to read from. The size of the buffer is calculated
     *             as the product of `data.size()` and `sizeof(Container::value_type)`.
     */
    template<typename Container>
    RamStream(const Container& data)
        : m_data(data.data()), m_size(data.size() * sizeof(typename Container::value_type)) {}

    std::streamsize pread(void* buf, std::streamsize count, std::streamoff offset) const final {
        assert(buf != nullptr);
        assert(count > 0);
        assert(offset >= 0);

        count = std::min(count, std::max<std::streamoff>(-1, size() - offset));
        if (count <= 0) return -1;

        std::memcpy(buf, &static_cast<const std::uint8_t*>(m_data)[offset], count);
        return count;
    }

    std::streamoff size() const noexcept final { return m_size; }

private:
    const void* m_data; ///< Pointer to the memory buffer.
    std::streamsize m_size; ///< Size of the memory buffer in bytes.
};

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
    std::uint32_t readBits(std::uint8_t count) {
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

#endif // CXX_UTILS_VFS_UTILS_H
