#ifndef CXX_UTILS_VFS_ZLIBSTREAM_H
#define CXX_UTILS_VFS_ZLIBSTREAM_H

#include "istream.h"
#include "../zlib.h"
#include <vector>
#include <cstdint>
#include <cassert>
#include <cstring>

namespace CxxUtils {

class ZLibStream final : public istream {
public:
    ZLibStream(const istream& stream) : ZLibStream(stream, stream.size() * 10) {}
    ZLibStream(const istream& stream, std::size_t expectedOutputSize) {
        std::vector<std::uint8_t> compressed(stream.size());
        auto readbytes = stream.pread(compressed.data(), compressed.size(), 0);
        if (readbytes != std::streamsize(compressed.size())) {
            throw std::ios_base::failure(
                "pread failed: read " + std::to_string(readbytes) +
                " instead of " + std::to_string(compressed.size()),
                std::error_code(EIO, std::generic_category())
            );
        }
        m_data = CxxUtils::zlib::decompress(compressed, expectedOutputSize);
    }

    std::streamsize pread(void* buf, std::streamsize count, std::streamoff offset) const final {
        assert(buf != nullptr);
        assert(count > 0);
        assert(offset >= 0);

        count = std::min(count, std::max<std::streamoff>(-1, size() - offset));
        if (count <= 0) return -1;

        std::memcpy(buf, &m_data[offset], count);
        return count;
    }

    std::streamoff size() const noexcept final {
        return m_data.size();
    }

private:
    std::vector<std::uint8_t> m_data;
};

}

#endif // CXX_UTILS_VFS_ZLIBSTREAM_H
