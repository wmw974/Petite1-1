// include/pif_header.hpp
#ifndef PIF_HEADER_HPP
#define PIF_HEADER_HPP

#include <cstdint>

#pragma pack(push, 1) // Ensures struct is packed tightly with no padding
struct PIFHeader {
    char magic[4];          // "PIF "
    uint8_t version;        // 1
    uint32_t width;
    uint32_t height;
    uint8_t channels;
    char profile[16];       // e.g., "archive", "photo_high"
    uint8_t reserved[38];   // Reserved for future use, total size 64 bytes
};
#pragma pack(pop)

#endif // PIF_HEADER_HPP