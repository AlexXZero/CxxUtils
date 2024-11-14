#ifndef CXX_UTILS_ZLIB_H
#define CXX_UTILS_ZLIB_H

#include <zlib.h>
#include <vector>
#include <cstdint>

namespace CxxUtils::zlib {

static inline std::vector<std::uint8_t> compress(const std::vector<std::uint8_t>& data, int compressionLevel = Z_BEST_SPEED)
{
    // Create zlib stream
    z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;

    // Initialize zlib stream for compression
    deflateInit(&stream, compressionLevel);

    // Set input data
    stream.avail_in = static_cast<uInt>(data.size());
    stream.next_in = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(data.data()));

    // Calculate the maximum possible size of compressed data
    uLong maxCompressedSize = deflateBound(&stream, stream.avail_in);

    // Create output buffer for compressed data
    std::vector<std::uint8_t> compressedData(maxCompressedSize);

    // Set output data
    stream.avail_out = static_cast<uInt>(compressedData.size());
    stream.next_out = reinterpret_cast<Bytef*>(compressedData.data());

    // Compress the data
    deflate(&stream, Z_FINISH);

    // Get the actual compressed data size
    uLong compressedSize = stream.total_out;

    // Clean up
    deflateEnd(&stream);

    // Resize the output vector to match the actual compressed data size
    compressedData.resize(compressedSize);

    return compressedData;
}

static inline std::vector<std::uint8_t> decompress(const std::vector<std::uint8_t>& compressedData, std::size_t expectedOutputSize)
{
    // Create zlib stream
    z_stream stream;
    stream.zalloc = Z_NULL;
    stream.zfree = Z_NULL;
    stream.opaque = Z_NULL;

    // Initialize zlib stream for decompression
    inflateInit(&stream);

    // Set input data
    stream.avail_in = static_cast<uInt>(compressedData.size());
    stream.next_in = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(compressedData.data()));

    // Create output buffer for decompressed data
    std::vector<std::uint8_t> decompressedData(expectedOutputSize);

    // Set output data
    stream.avail_out = static_cast<uInt>(decompressedData.size());
    stream.next_out = reinterpret_cast<Bytef*>(decompressedData.data());

    // Decompress the data
    (void)inflate(&stream, Z_FINISH);

    // Get the actual decompressed data size
    uLong decompressedSize = stream.total_out;

    // Clean up
    inflateEnd(&stream);

    if (decompressedSize == 0) return compressedData;

    // Resize the output vector to match the actual decompressed data size
    decompressedData.resize(decompressedSize);

    return decompressedData;
}

static inline std::vector<std::uint8_t> decompress(const std::vector<std::uint8_t>& compressedData)
{
    return decompress(compressedData, compressedData.size() * 10u);  // Initial size assumption
}

}

#endif // CXX_UTILS_ZLIB_H
