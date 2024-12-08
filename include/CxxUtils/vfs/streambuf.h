#ifndef CXX_UTILS_VFS_STREAMBUF_H
#define CXX_UTILS_VFS_STREAMBUF_H

#include <memory>
#include <streambuf>
#include <cassert>
#include "istream.h"

namespace CxxUtils {

/**
 * @class streambuf
 * @brief Implementation of `std::streambuf` used by `CxxUtils::ifstream`.
 *
 * This class provides a custom implementation of `std::streambuf` that reads
 * data from a `CxxUtils::istream` object.
 *
 * The class is designed to wrap an `istream` object and manage reading operations
 * efficiently while maintaining a current position within the stream.
 */
class streambuf final : public std::streambuf {
public:
    /**
     * @brief Constructs a `streambuf` object by wrapping an existing `CxxUtils::istream` object.
     *
     * This constructor takes ownership of the provided `istream` object, using it
     * to perform all stream operations. The stream position can optionally be initialized
     * with an offset.
     *
     * @param stream A shared pointer to an existing `CxxUtils::istream` object.
     * @param offset The initial position within the stream (default is 0).
     */
    streambuf(const std::shared_ptr<istream> stream, std::streamoff offset = 0)
            : m_stream(stream), m_offset(offset) {}

protected:
    /**
     * @brief Reads a sequence of characters directly into a user-provided buffer.
     *
     * This method overrides `std::streambuf::xsgetn` to read a specified number
     * of bytes from the wrapped `istream` object into the provided buffer. The
     * method updates the internal offset after a successful read.
     *
     * @param[out] s Pointer to the buffer where the characters will be stored.
     * @param count The maximum number of characters to read.
     * @return The number of characters actually read.
     * @throws std::ios_base::failure if an error occurs during reading.
     */
    std::streamsize xsgetn(char* s, std::streamsize count) override {
        assert(s != nullptr);
        assert(count > 0);

        if (m_offset >= m_stream->size()) {
            return 0;
        }

        count = std::min(count, m_stream->size() - m_offset);
        std::streamsize readBytes = m_stream->pread(s, count, m_offset);

        if (readBytes > 0) {
            m_offset += readBytes;
        }

        return readBytes;
    }

    /**
     * @brief Retrieves the next character in the sequence without advancing the position.
     *
     * This method overrides `std::streambuf::underflow` to peek at the next
     * character in the stream. If the end of the stream is reached, it returns `EOF`.
     *
     * @return The next character as an integer, or `traits_type::eof()` if the end
     *         of the stream is reached or an error occurs.
     */
    int underflow() override {
        if (m_offset >= m_stream->size()) {
            return traits_type::eof();
        }

        char ch;
        std::streamsize readBytes = m_stream->pread(&ch, sizeof(ch), m_offset);
        if (readBytes <= 0) {
            return traits_type::eof(); // No more data
        }

        m_offset += readBytes;
        return traits_type::to_int_type(ch);
    }

    /**
     * @brief Adjusts the position within the stream to an absolute offset.
     *
     * This method overrides `std::streambuf::seekpos` to set the stream position
     * to the specified absolute offset. If the offset is out of bounds, it fails.
     *
     * @param offset The new position as an absolute offset from the beginning of the stream.
     * @param which Specifies the open mode (ignored in this implementation).
     * @return The new position if successful, or `std::streampos(-1)` if the operation fails.
     */
    std::streampos seekpos(std::streampos offset, std::ios_base::openmode /*which*/) override {
        if (offset < 0 || offset > m_stream->size()) {
            return std::streampos(-1);
        }
        return m_offset = offset;
    }

    /**
     * @brief Adjusts the position within the stream relative to a base position.
     *
     * This method overrides `std::streambuf::seekoff` to move the stream position
     * relative to the beginning, current position, or end of the stream.
     *
     * @param offset The relative position offset.
     * @param dir Specifies the base position (`beg`, `cur`, or `end`).
     * @param which Specifies the open mode (ignored in this implementation).
     * @return The new position if successful, or `std::streampos(-1)` if the operation fails.
     */
    std::streampos seekoff(std::streamoff offset, std::ios_base::seekdir dir,
                           std::ios_base::openmode which) override {
        switch (dir) {
        case std::ios_base::beg: return seekpos(offset, which);
        case std::ios_base::cur: return seekpos(m_offset + offset, which);
        case std::ios_base::end: return seekpos(m_stream->size() + offset, which);
        }
        return std::streampos(-1);
    }

private:
    std::shared_ptr<istream> m_stream; ///< The underlying file stream.
    std::streamoff m_offset; ///< The current position within the stream.
};

}

#endif // CXX_UTILS_VFS_STREAMBUF_H
