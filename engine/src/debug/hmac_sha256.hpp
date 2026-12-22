#ifndef PROTEUS_HMAC_SHA256_HPP
#define PROTEUS_HMAC_SHA256_HPP

#include <cstddef>
#include <cstdint>

namespace proteus::debug::crypto {
void hmac_sha256(const std::uint8_t* key, std::size_t key_size,
                 const std::uint8_t* data, std::size_t data_size,
                 std::uint8_t output[32]);
}

#endif
