#ifndef PROTEUS_ENDIAN_H
#define PROTEUS_ENDIAN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Read/write fixed-width byte-order values without aligned loads or casts. */
static inline uint16_t proteus_read_be16(const void* source) {
    const uint8_t* bytes = (const uint8_t*)source;
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}
static inline uint32_t proteus_read_be32(const void* source) {
    const uint8_t* bytes = (const uint8_t*)source;
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) | (uint32_t)bytes[3];
}
static inline uint64_t proteus_read_be64(const void* source) {
    const uint8_t* bytes = (const uint8_t*)source;
    return ((uint64_t)proteus_read_be32(bytes) << 32) | proteus_read_be32(bytes + 4);
}
static inline uint16_t proteus_read_le16(const void* source) {
    const uint8_t* bytes = (const uint8_t*)source;
    return (uint16_t)(((uint16_t)bytes[1] << 8) | bytes[0]);
}
static inline uint32_t proteus_read_le32(const void* source) {
    const uint8_t* bytes = (const uint8_t*)source;
    return ((uint32_t)bytes[3] << 24) | ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[1] << 8) | (uint32_t)bytes[0];
}
static inline uint64_t proteus_read_le64(const void* source) {
    const uint8_t* bytes = (const uint8_t*)source;
    return ((uint64_t)proteus_read_le32(bytes + 4) << 32) | proteus_read_le32(bytes);
}
static inline void proteus_write_be16(void* destination, uint16_t value) {
    uint8_t* bytes = (uint8_t*)destination;
    bytes[0] = (uint8_t)(value >> 8);
    bytes[1] = (uint8_t)value;
}
static inline void proteus_write_be32(void* destination, uint32_t value) {
    uint8_t* bytes = (uint8_t*)destination;
    bytes[0] = (uint8_t)(value >> 24);
    bytes[1] = (uint8_t)(value >> 16);
    bytes[2] = (uint8_t)(value >> 8);
    bytes[3] = (uint8_t)value;
}
static inline void proteus_write_be64(void* destination, uint64_t value) {
    uint8_t* bytes = (uint8_t*)destination;
    proteus_write_be32(bytes, (uint32_t)(value >> 32));
    proteus_write_be32(bytes + 4, (uint32_t)value);
}
static inline void proteus_write_le16(void* destination, uint16_t value) {
    uint8_t* bytes = (uint8_t*)destination;
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
}
static inline void proteus_write_le32(void* destination, uint32_t value) {
    uint8_t* bytes = (uint8_t*)destination;
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8);
    bytes[2] = (uint8_t)(value >> 16);
    bytes[3] = (uint8_t)(value >> 24);
}
static inline void proteus_write_le64(void* destination, uint64_t value) {
    uint8_t* bytes = (uint8_t*)destination;
    proteus_write_le32(bytes, (uint32_t)value);
    proteus_write_le32(bytes + 4, (uint32_t)(value >> 32));
}

#ifdef __cplusplus
}
#endif

#endif
