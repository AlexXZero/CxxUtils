#ifndef CXX_UTILS_VFS_IFSTREAM_H
#define CXX_UTILS_VFS_IFSTREAM_H

#include <array>
#include <vector>
#include <memory>
#include <istream>
#include "istream.h"
#include "streambuf.h"
#include "../endian.h"
#include "vfs.h"

namespace CxxUtils {

/**
 * @class ifstream
 * @brief Custom input file stream with shared ownership, using `CxxUtils::istream` as the underlying file stream.
 *
 * This class extends both `CxxUtils::istream` and `std::istream` to provide an
 * input file stream. It supports integration with virtual filesystems and offers
 * functionality for reading from files and handling file streams with support for
 * shared ownership of the underlying stream.
 */
class ifstream final : public istream, public std::istream {
public:
    /**
     * @brief Opens a file through the virtual filesystem (See `CxxUtils::vfs`).
     *
     * This constructor initializes the input file stream with a file path and an optional open mode.
     *
     * @param filePath The path to the file to open.
     * @param mode Optional file open mode. Supports standard input file modes.
     */
    explicit ifstream(const std::string& filePath, std::ios::openmode mode = std::ios::in)
            : ifstream(vfs::open(filePath, mode), mode) {}

    /**
     * @brief Constructs an `ifstream` object by wrapping an existing `CxxUtils::istream` object.
     *
     * This constructor allows creating an `ifstream` using a shared pointer to an existing `istream` object.
     *
     * @param stream A shared pointer to an existing `CxxUtils::istream` object.
     * @param mode Optional file open mode. Supports standard input file modes.
     */
    explicit ifstream(std::shared_ptr<istream> stream, std::ios::openmode mode = std::ios::in)
            : std::istream(&m_buffer), m_stream(stream), m_buffer(m_stream) {
        // Attempt to unwrap if `m_stream` is a `CxxUtils::ifstream` (optimisation to avoid extra abstract layers)
        while (auto ifs = std::dynamic_pointer_cast<CxxUtils::ifstream>(m_stream)) {
            m_stream = ifs->m_stream;       // Replace with the actual function to fetch the underlying stream
            m_buffer = streambuf(m_stream); // Update the buffer to reflect the unwrapped stream
        }

        // Handle optional `ate` mode to move to the end of the file on open
        if (mode & std::ios::ate) {
            std::istream::seekg(0, std::ios::end);
        }
    }

    /**
     * @brief Constructs an `ifstream` object from a given STL input stream.
     *
     * This constructor accepts any type of input stream that is derived from `std::istream`
     * (e.g., `std::ifstream`, `std::stringstream`) and initializes the `ifstream` instance
     * using a shared standard stream.
     *
     * @tparam T The type of the input stream, which must be derived from `std::istream`.
     * @param istream An input stream instance to initialize the `ifstream`.
     */
    template<typename T, typename = std::enable_if_t<std::is_base_of_v<std::istream, T>>>
    explicit ifstream(T&& istream)
            : ifstream(std::make_shared<SharedStdStream>(
                       std::make_unique<T>(std::forward<T>(istream)))) {}

    /**
     * @brief Move constructor.
     * @param other An rvalue reference to the source `ifstream` object.
     */
    ifstream(ifstream&& other)
            : std::istream(&m_buffer),
            m_stream(other.m_stream), m_buffer(std::move(other.m_buffer)) {}

    /**
     * @brief Copy constructor.
     * @param other A const reference to the source `ifstream` object.
     */
    ifstream(const ifstream& other)
            : std::ios(), std::istream(&m_buffer),
            m_stream(other.m_stream), m_buffer(other.m_buffer) {}

    /**
     * @brief Default destructor.
     */
    ~ifstream() final = default;

    /**
     * @brief Reads data from the file starting at a specified offset.
     *
     * @param[out] buf Buffer to store the read data.
     * @param[in] size Number of bytes to read.
     * @param[in] offset The offset, in bytes, from the beginning of the file to start reading.
     * @return The number of bytes successfully read, or a negative value on error.
     */
    std::streamsize pread(void *buf, std::streamsize size, std::streamoff offset) const final {
        return m_stream->pread(buf, size, offset);
    }

    /**
     * @brief Returns the total size of the file in bytes.
     * @return File size in bytes.
     */
    std::streamoff size() const noexcept final {
        return m_stream->size();
    }

    /**
     * @brief Peeks data from the current offset without advancing the offset.
     * @param buf Pointer to the buffer where the read data will be stored.
     * @param size Number of bytes to read.
     */
    const ifstream& peek(void *buf, std::streamsize size) const {
        auto readBytes = pread(buf, size, tell());
        if (readBytes < size) {
            throw std::ios_base::failure(
                "pread failed: read " + std::to_string(readBytes) +
                " instead of " + std::to_string(size),
                std::error_code(EIO, std::generic_category())
            );
        }
        return *this;
    }

    /**
     * @brief Reads data from the current offset and advances the offset.
     * @param buf Pointer to the buffer where the read data will be stored.
     * @param size Number of bytes to read.
     */
    ifstream& read(void *buf, std::size_t size) {
        std::istream::read(static_cast<char*>(buf), size);
        return *this;
    }

    /**
     * @brief Sets the offset for subsequent read operations.
     * @param offset The offset to set.
     * @param dir Specifies the base position (`beg`, `cur`, or `end`).
     */
    ifstream& seek(std::streamoff offset, std::ios::seekdir dir = std::ios::beg) {
        std::istream::seekg(offset, dir);
        return *this;
    }

    /**
     * @brief Advances the current file offset by a specified number of bytes.
     * @param size The number of bytes to skip.
     */
    ifstream& skip(std::streamoff size) {
        return seek(size, std::ios::cur);
    }

    /**
     * @brief Gets the current offset.
     * @return The current offset in bytes.
     */
    std::streamoff tell() const {
        return const_cast<ifstream*>(this)->tellg();
    }

    /**
     * @brief Reads a value of type T from the current offset and advances the offset.
     * @tparam T The type of value to read.
     * @tparam Endian The endian format used for storing the value.
     * @return The value of type T read from the current offset.
     */
    template<typename T, CxxUtils::endian Endian = endian::native>
    T read() {
        T buffer{};
        read(reinterpret_cast<char*>(&buffer), sizeof(buffer));
        if constexpr (Endian != endian::native) {
            buffer = byteswap(buffer);
        }
        return buffer;
    }

    /**
     * @brief Reads an array of values of type T from the current offset.
     * @tparam T The type of values to read.
     * @tparam N The number of values to read.
     * @tparam Endian The endian format used for storing the values.
     * @return An array of values of type T read from the current offset.
     */
    template<typename T, std::size_t N, CxxUtils::endian Endian = endian::native>
    std::array<T, N> readArray() {
        std::array<T, N> buffer{};
        read(reinterpret_cast<char*>(buffer.data()), sizeof(T) * buffer.size());
        if constexpr (Endian != endian::native) {
            for (auto& value : buffer) {
                value = byteswap(value);
            }
        }
        return buffer;
    }

    /**
     * @brief Reads a vector of values of type T from the current offset.
     * @tparam T The type of values to read.
     * @tparam Endian The endian format used for storing the values.
     * @param size The number of values to read.
     * @return A vector of values of type T read from the current offset.
     */
    template<typename T, CxxUtils::endian Endian = endian::native>
    std::vector<T> readVector(std::size_t size) {
        std::vector<T> buffer(size);
        read(reinterpret_cast<char*>(buffer.data()), sizeof(T) * buffer.size());
        if constexpr (Endian != endian::native) {
            for (auto& value : buffer) {
                value = byteswap(value);
            }
        }
        return buffer;
    }

    /**
     * @brief Peeks a value of type T from the current offset without advancing the offset.
     * @tparam T The type of value to peek.
     * @tparam Endian The endian format used for storing the value.
     * @return The value of type T read from the current offset.
     */
    template<typename T, CxxUtils::endian Endian = endian::native>
    T peek() const {
        T buffer{};
        peek(reinterpret_cast<char*>(&buffer), sizeof(buffer));
        if constexpr (Endian != endian::native) {
            buffer = byteswap(buffer);
        }
        return buffer;
    }

    /**
     * @brief Peeks an array of values of type T from the current offset.
     * @tparam T The type of values to read.
     * @tparam N The number of values to read.
     * @tparam Endian The endian format used for storing the values.
     * @return An array of values of type T read from the current offset.
     */
    template<typename T, std::size_t N, CxxUtils::endian Endian = endian::native>
    std::array<T, N> peekArray() const {
        std::array<T, N> buffer{};
        peek(reinterpret_cast<char*>(buffer.data()), sizeof(T) * buffer.size());
        if constexpr (Endian != endian::native) {
            for (auto& value : buffer) {
                value = byteswap(value);
            }
        }
        return buffer;
    }

    /**
     * @brief Peeks a vector of values of type T from the current offset.
     * @tparam T The type of values to read.
     * @tparam Endian The endian format used for storing the values.
     * @param size The number of values to read.
     * @return A vector of values of type T read from the current offset.
     */
    template<typename T, CxxUtils::endian Endian = endian::native>
    std::vector<T> peekVector(std::size_t size) const {
        std::vector<T> buffer(size);
        peek(reinterpret_cast<char*>(buffer.data()), sizeof(T) * buffer.size());
        if constexpr (Endian != endian::native) {
            for (auto& value : buffer) {
                value = byteswap(value);
            }
        }
        return buffer;
    }

    /**
     * @brief Returns a pointer to the used underlying input stream.
     * @return std::shared_ptr<istream> Shared pointer to the input stream.
     */
    std::shared_ptr<istream> shareUnderlineStream() const noexcept {
        return m_stream;
    }

private:
    std::shared_ptr<istream> m_stream; ///< The underlying file stream.
    streambuf m_buffer; ///< The stream buffer used by std::istream for managing file operations.
};

}

#endif // CXX_UTILS_VFS_IFSTREAM_H
