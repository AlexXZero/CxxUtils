#ifndef CXX_UTILS_VFS_VFS_H
#define CXX_UTILS_VFS_VFS_H

#include "istream.h"
#include "../reversed.h"
#include <filesystem>
#include <algorithm>
#include <variant>
#include <fstream>
#include <istream>
#include <vector>
#include <memory>
#include <mutex>
#include <cassert>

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

class iFileSystem {
public:
    virtual ~iFileSystem() = default;
    virtual std::shared_ptr<istream> open(const std::filesystem::path& path, std::ios::openmode mode = std::ios::in) = 0;
    virtual bool exists(const std::filesystem::path& path) const = 0;
};

class vfs {
public:
    /**
     * @brief Opens a file stream from the mounted filesystems or the native filesystem.
     *
     * This method searches for the file in the mounted filesystems first. If the file is not found
     * in any mounted filesystem, it tries to open the file in the native filesystem.
     *
     * @param path The path to the file to open.
     * @param mode The open mode (e.g., `std::ios::bin | std::ios::ate`).
     * @return A shared pointer to an input stream (`std::shared_ptr<istream>`).
     * @throws std::ios_base::failure If the file cannot be opened in any filesystem.
     */
    static std::shared_ptr<istream> open(const std::filesystem::path& path, std::ios::openmode mode) {
        // Review mounted FS to find required path
        for (const auto& [mountPath, fsVariant] : reverse(instance().m_mounted)) {
            // Check if the file path matches this filesystem's mount path
            if (path.native().compare(0, mountPath.native().size(), mountPath.native()) == 0) {
                std::filesystem::path relativePath = std::filesystem::relative(path, mountPath);
                auto& fs = resolveFileSystemVariant(fsVariant);
                if (fs.exists(relativePath)) {
                    return fs.open(relativePath, mode);
                }
            }
        }

        // When file wasn't found at any mounted FS, then search it at native FS
        auto stream = std::make_unique<std::ifstream>(path, mode);
        if (!stream->is_open()) {
            throw std::ios_base::failure("Failed to open file: " + path.string(), std::error_code(errno, std::generic_category()));
        }
        return std::make_shared<SharedStdStream>(std::move(stream));
    }

    static bool exists(const std::filesystem::path& path) {
        // Review mounted FS to find required path
        for (const auto& [mountPath, fsVariant] : reverse(instance().m_mounted)) {
            // Check if the file path matches this filesystem's mount path
            if (path.native().compare(0, mountPath.native().size(), mountPath.native()) == 0) {
                std::filesystem::path relativePath = std::filesystem::relative(path, mountPath);
                auto& fs = resolveFileSystemVariant(fsVariant);
                if (fs.exists(relativePath)) {
                    return true;
                }
            }
        }

        // When file wasn't found at any mounted FS, then search it at native FS
        return std::filesystem::exists(path);
    }

    /**
     * @brief Mounts an external filesystem reference at a specified path.
     *
     * This method does not take ownership of the filesystem instance.
     * The caller must ensure the filesystem remains valid for the duration of its usage.
     *
     * @param filesystem Reference to the filesystem instance to mount.
     * @param path Path where the filesystem will be mounted.
     */
    static void mount(iFileSystem& filesystem, const std::string& path) {
        instance().m_mounted.emplace_back(std::make_pair(path, std::ref(filesystem)));
    }

    /**
     * @brief Mounts a filesystem instance at a specified path, taking ownership.
     *
     * This method transfers ownership of the filesystem instance to the mount system.
     *
     * @param filesystem Unique pointer to the filesystem instance to mount.
     * @param path Path where the filesystem will be mounted.
     */
    static void mount(std::unique_ptr<iFileSystem> filesystem, const std::string& path) {
        instance().m_mounted.emplace_back(std::make_pair(path, std::move(filesystem)));
    }

    /**
     * @brief Mounts a filesystem instance using perfect forwarding.
     *
     * This method constructs the filesystem using the provided instance and transfers
     * ownership to the mount system. It supports both rvalue and lvalue references.
     *
     * @tparam FileSystem Type of the filesystem, which must inherit from iFileSystem.
     * @param filesystem The filesystem instance to mount.
     * @param path Path where the filesystem will be mounted.
     */
    template<typename FileSystem,
             typename = std::enable_if_t<std::is_base_of_v<iFileSystem, std::decay_t<FileSystem>>>>
    static void mount(FileSystem&& filesystem, const std::string& path) {
        mount(std::make_unique<std::decay_t<FileSystem>>(std::forward<FileSystem>(filesystem)), path);
    }

    /**
     * @brief Constructs and mounts a new filesystem instance at the specified path.
     *
     * This method constructs the filesystem in place using the provided arguments.
     * Ownership of the instance is transferred to the mount system.
     *
     * @tparam FileSystem Type of the filesystem to construct, which must inherit from iFileSystem.
     * @tparam Args Variadic template for constructor arguments.
     * @param path Path where the filesystem will be mounted.
     * @param args Arguments to forward to the filesystem constructor.
     */
    template<typename FileSystem, typename... Args,
             typename = std::enable_if_t<std::is_base_of_v<iFileSystem, FileSystem>>>
    static void mount(const std::string& path, Args&&... args) {
        mount(std::make_unique<FileSystem>(std::forward<Args...>(args...)), path);
    }

    /**
     * @brief Unmounts the filesystem at the specified path.
     *
     * This method removes the filesystem mounted at the given path.
     * If the filesystem is owned by the mount system, it will be destroyed.
     * If the path is not found, no action is taken.
     *
     * @param path Path where the filesystem is currently mounted.
     */
    static void umount(const std::string& path) {
        auto& self = instance();

        // Perform a reversed search for the proper order of removing
        auto it = std::find_if(self.m_mounted.rbegin(), self.m_mounted.rend(),
            [&path](const auto& pair) { return pair.first == path; }
        );

        if (it != self.m_mounted.rend()) {
            auto normalIt = std::next(it).base();// Convert the reverse iterator back to a normal iterator
            self.m_mounted.erase(normalIt); // Remove the mounted filesystem
        }
    }

private:
    /**
     * @brief Represents a variant type for managing ownership of filesystem instances.
     *
     * The `FileSystemVariant` type supports two ownership models:
     * - `std::unique_ptr<iFileSystem>`: Indicates ownership of the filesystem instance.
     * - `std::reference_wrapper<iFileSystem>`: Indicates a non-owning reference to an existing filesystem instance.
     *
     * **Ownership considerations:**
     * - For `std::unique_ptr`, the mount system is responsible for the lifetime of the filesystem.
     * - For `std::reference_wrapper`, the caller is responsible for ensuring the referenced filesystem remains valid.
     *
     * This design allows seamless integration of dynamically created filesystems and externally managed ones.
     */
    using FileSystemVariant = std::variant<std::unique_ptr<iFileSystem>, std::reference_wrapper<iFileSystem>>;

    /**
     * @brief Extracts a reference to the `iFileSystem` instance from a `FileSystemVariant`.
     *
     * This helper function retrieves the underlying `iFileSystem` instance from a `FileSystemVariant`,
     * regardless of whether the variant holds a `std::unique_ptr<iFileSystem>` (owned)
     * or a `std::reference_wrapper<iFileSystem>` (non-owned).
     *
     * @param fsVariant The `FileSystemVariant` holding the filesystem instance.
     * @return A reference to the `iFileSystem` instance contained within the variant.
     * @throws std::runtime_error If the `FileSystemVariant` holds an unsupported or invalid type.
     */
    static iFileSystem& resolveFileSystemVariant(const FileSystemVariant& fsVariant) {
        if (std::holds_alternative<std::unique_ptr<iFileSystem>>(fsVariant))
            return *std::get<std::unique_ptr<iFileSystem>>(fsVariant);
        else if (std::holds_alternative<std::reference_wrapper<iFileSystem>>(fsVariant))
            return std::get<std::reference_wrapper<iFileSystem>>(fsVariant);
        else
            throw std::runtime_error("Impossible FS holder variant");
    }

    /**
     * @brief Provides access to the singleton instance of the `vfs` class.
     *
     * This method ensures that only one instance of the `vfs` class exists,
     * and provides a global point of access to it.
     *
     * @return A reference to the singleton `vfs` instance.
     */
    static vfs& instance() {
        static vfs instance;
        return instance;
    }

private:
    /**
     * @brief Represents a collection of mounted filesystems.
     *
     * Each entry in the vector consists of:
     * - A path where the filesystem is mounted (`std::filesystem::path`).
     * - A `FileSystemVariant`: Specifies ownership or a reference to the filesystem instance.
     *
     * This structure allows managing multiple mounted filesystems with mixed ownership types.
     */
    std::vector<std::pair<std::filesystem::path, FileSystemVariant>> m_mounted;
};

}

#endif // CXX_UTILS_VFS_VFS_H
