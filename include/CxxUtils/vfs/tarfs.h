#ifndef CXX_UTILS_VFS_TARFS_H
#define CXX_UTILS_VFS_TARFS_H

#include "vfs.h"
#include "utils.h"
#include <map>

namespace CxxUtils {

class TarFS final : public iFileSystem {
public:
    TarFS(const std::filesystem::path& path, std::ios::openmode mode = std::ios::in)
        : TarFS(vfs::open(path, mode)) {}

    TarFS(std::shared_ptr<istream> stream) : m_stream(stream) {
        constexpr std::size_t blockSize = 512;
        constexpr std::size_t nameSize = 100;
        constexpr std::size_t sizeOffset = 124;
        constexpr std::size_t sizeLength = 12;

        std::streamoff blockOffset = 0;
        while (blockOffset + std::streamoff(blockSize) < stream->size()) {
            char header[blockSize];
            if (m_stream->pread(header, blockSize, blockOffset) < std::streamoff(blockSize)) {
                break;
            }

            if (std::all_of(header, header + blockSize, [](char c) { return c == '\0'; })) {
                break; // End of archive
            }

            std::string fileName(header, nameSize);
            fileName.erase(std::find(fileName.begin(), fileName.end(), '\0'), fileName.end());

            std::string sizeStr(header + sizeOffset, sizeLength);
            sizeStr.erase(std::find(sizeStr.begin(), sizeStr.end(), '\0'), sizeStr.end());
            std::streamsize fileSize = std::stoull(sizeStr, nullptr, 8);

            std::streamoff contentOffset = blockOffset + std::streamoff(blockSize);
            m_items[fileName] = {contentOffset, fileSize};

            std::streamoff nextHeader = std::size_t(contentOffset) + ((std::size_t(fileSize) + blockSize - 1) / blockSize) * blockSize;
            blockOffset = nextHeader;
        }
    }

    std::shared_ptr<istream> open(const std::filesystem::path& path, std::ios::openmode mode = std::ios::in) final {
        auto it = m_items.find(path);
        if (it == m_items.end()) {
            throw std::runtime_error("File not found in TAR: " + path.string());
        }
        return std::make_shared<PartStream>(m_stream, it->second.offset, it->second.size);
    }

    bool exists(const std::filesystem::path& path) const final {
        return m_items.count(path) > 0;
    }

private:
    struct ItemInfo {
        std::streamoff offset; // Offset of file content in the archive
        std::streamoff size;   // Size of the file content
    };

    std::map<std::filesystem::path, ItemInfo> m_items;
    std::shared_ptr<istream> m_stream;
};

}

#endif // CXX_UTILS_VFS_TARFS_H
