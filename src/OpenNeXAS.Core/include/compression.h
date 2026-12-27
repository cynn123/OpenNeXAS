#pragma once

#include <cstdint>
#include <vector>

namespace nexas {

std::vector<uint8_t> lzss_decompress(const uint8_t* src, size_t src_size, size_t dst_size);
std::vector<uint8_t> huffman_decode(const uint8_t* src, size_t src_size, size_t dst_size);

// Deflate decompression (zlib raw deflate)
std::vector<uint8_t> deflate_decompress(const uint8_t* src, size_t src_size, size_t dst_size);

// Zstandard frames (zstd.cpp). Data that cannot be read gives what came out before it.
std::vector<uint8_t> zstd_decompress(const uint8_t* src, size_t src_size, size_t dst_size);

} // namespace nexas
