#ifndef CXX_UTILS_VFS_UTILS_H
#define CXX_UTILS_VFS_UTILS_H

#include "istream.h"
#include <istream>
#include <memory>
#include <mutex>
#include <cassert>
#include <cstring> // std::memcpy

namespace CxxUtils {

/**
 * @class SharedStdStream
 * @brief A file reader that handles reading from native STL input streams.
 *
 * This class is derived from the `istream` interface and provides functionality
 * to read data from files using STL file streams. It handles size determination,
 * and data reading while throwing exceptions on errors.
 *
 * @note The instance of the class can be shared between a few its copies.
 */
class SharedStdStream final : public istream {
public:
    // Constructor taking an std::unique_ptr<std::istream>
    SharedStdStream(std::unique_ptr<std::istream> stream)
            : p_impl(std::make_shared<Impl>(std::move(stream))) {}

    std::streamsize pread(void* buf, std::streamsize count, std::streamoff offset) const final {
        assert(buf != nullptr);
        assert(count > 0);
        assert(offset >= 0);

        std::lock_guard<std::mutex> lock(p_impl->mutex);
        auto& stream = *p_impl->stream;

        // Seek to the desired position and read
        stream.seekg(offset, std::ios::beg);
        if (!stream.good()) {
            return -1; // Indicate failure
        }

        stream.read(static_cast<char*>(buf), count);
        return stream.gcount();
    }

    std::streamoff size() const noexcept final  {
        return p_impl->size;
    }

private:
    struct Impl {
        std::unique_ptr<std::istream> stream;
        std::streamoff size = 0;
        std::mutex mutex;

        Impl(std::unique_ptr<std::istream> stream)
            : stream(std::move(stream))
            , size(this->stream->seekg(0, std::ios::end).tellg()) {}
    };

    std::shared_ptr<Impl> p_impl;
};

/**
 * @class PartStream
 * @brief An input stream that reads from a subset of another input stream.
 *
 * This class implements the `CxxUtils::istream` interface and allows reading
 * from a specified part of another stream, defined by an offset and a size.
 */
class PartStream final : public istream {
public:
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
#if 0 // Including "ifstream.h" is required, but it introduces a recursive include dependency
            if (auto inputFileStream = std::dynamic_pointer_cast<ifstream>(m_stream)) {
                // Flatten all `ifstream` layers
                while (auto nestedStream = std::dynamic_pointer_cast<ifstream>(inputFileStream->underline_stream())) {
                    inputFileStream = nestedStream;
                }
                // Check if the base stream is another `PartStream`
                if (auto partStream = std::dynamic_pointer_cast<PartStream>(inputFileStream->underline_stream())) {
                    m_offset += partStream->m_offset;
                    m_stream = partStream->m_stream;
                    continue; // Re-check the new `m_stream`
                }
            }
#endif
            break; // Exit if no further unwrapping is possible
        }
    }

    std::streamsize pread(void* buf, std::streamsize count, std::streamoff offset) const final {
        assert(buf != nullptr);
        assert(count > 0);
        assert(offset >= 0);

        count = std::min(count, std::max<std::streamoff>(-1, m_size - offset));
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

        count = std::min(count, std::max<std::streamoff>(-1, m_size - offset));
        if (count <= 0) return -1;

        std::memcpy(buf, &static_cast<const std::uint8_t*>(m_data)[offset], count);
        return count;
    }

    std::streamoff size() const noexcept final { return m_size; }

private:
    const void* m_data; ///< Pointer to the memory buffer.
    std::streamsize m_size; ///< Size of the memory buffer in bytes.
};

}

#endif // CXX_UTILS_VFS_UTILS_H
