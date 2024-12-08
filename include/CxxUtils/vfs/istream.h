#ifndef CXX_UTILS_VFS_ISTREAM_H
#define CXX_UTILS_VFS_ISTREAM_H

#include <ios>

namespace CxxUtils {

/**
 * @class istream
 * @brief Interface for read-only file operations.
 *
 * This interface defines methods for reading data from files and querying their sizes.
 * It assumes that instances are copyable since the provided methods do not modify
 * the internal state of the class.
 */
class istream {
public:
    /**
     * @brief Virtual destructor for safe polymorphic use.
     */
    virtual ~istream() = default;

    /**
     * @brief Reads data from the file starting at a specified offset.
     *
     * This method reads a specified number of bytes from the file and stores
     * the data in the provided buffer. The reading starts from the specified
     * offset in the file.
     *
     * @param[out] buf Pointer to the buffer where the read data will be stored.
     * @param[in] size The number of bytes to read.
     * @param[in] offset The offset, in bytes, from the beginning of the file to
     *                   start reading from.
     * @return The number of bytes successfully read, or a negative value in case
     *         of an error.
     * @throws std::ios_base::failure if an error occurs during reading.
     */
    virtual std::streamsize pread(void *buf, std::streamsize size, std::streamoff offset) const = 0;

    /**
     * @brief Retrieves the total size of the file.
     * @return The size of the file in bytes.
     */
    virtual std::streamoff size() const noexcept = 0;
};

}

#endif // CXX_UTILS_VFS_ISTREAM_H
