#include "content_hash.hpp"

#include <array>
#include <cstdint>
#include <fstream>
#include <stdexcept>

namespace proteus::host {
namespace {
constexpr std::array<std::uint32_t, 64> constants = {
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
    0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
    0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
    0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
    0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
    0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
};
inline std::uint32_t rotate_right(std::uint32_t value, unsigned amount) {
    return (value >> amount) | (value << (32u - amount));
}
void transform(std::array<std::uint32_t, 8>& state, const unsigned char* block) {
    std::array<std::uint32_t, 64> words{};
    for (std::size_t i = 0; i < 16; ++i) {
        const std::size_t j = i * 4;
        words[i] = (std::uint32_t(block[j]) << 24) | (std::uint32_t(block[j + 1]) << 16) |
                   (std::uint32_t(block[j + 2]) << 8) | std::uint32_t(block[j + 3]);
    }
    for (std::size_t i = 16; i < words.size(); ++i) {
        const auto s0 = rotate_right(words[i - 15], 7) ^ rotate_right(words[i - 15], 18) ^ (words[i - 15] >> 3);
        const auto s1 = rotate_right(words[i - 2], 17) ^ rotate_right(words[i - 2], 19) ^ (words[i - 2] >> 10);
        words[i] = words[i - 16] + s0 + words[i - 7] + s1;
    }
    auto a=state[0], b=state[1], c=state[2], d=state[3];
    auto e=state[4], f=state[5], g=state[6], h=state[7];
    for (std::size_t i = 0; i < words.size(); ++i) {
        const auto s1 = rotate_right(e, 6) ^ rotate_right(e, 11) ^ rotate_right(e, 25);
        const auto choose = (e & f) ^ (~e & g);
        const auto temp1 = h + s1 + choose + constants[i] + words[i];
        const auto s0 = rotate_right(a, 2) ^ rotate_right(a, 13) ^ rotate_right(a, 22);
        const auto majority = (a & b) ^ (a & c) ^ (b & c);
        const auto temp2 = s0 + majority;
        h=g; g=f; f=e; e=d+temp1; d=c; c=b; b=a; a=temp1+temp2;
    }
    state[0]+=a; state[1]+=b; state[2]+=c; state[3]+=d;
    state[4]+=e; state[5]+=f; state[6]+=g; state[7]+=h;
}
}

std::string file_sha256(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Could not read file for SHA-256: " + path.string());
    std::array<std::uint32_t, 8> state = {
        0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
        0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u
    };
    std::array<unsigned char, 64> block{};
    std::uint64_t total = 0;
    while (input) {
        input.read(reinterpret_cast<char*>(block.data()), static_cast<std::streamsize>(block.size()));
        const auto count = static_cast<std::size_t>(input.gcount());
        total += count;
        if (count == block.size()) {
            transform(state, block.data());
        } else {
            block[count] = 0x80;
            if (count >= 56) {
                for (std::size_t i = count + 1; i < block.size(); ++i) block[i] = 0;
                transform(state, block.data());
                block.fill(0);
            } else {
                for (std::size_t i = count + 1; i < 56; ++i) block[i] = 0;
            }
            const std::uint64_t bits = total * 8;
            for (unsigned i = 0; i < 8; ++i) block[63 - i] = static_cast<unsigned char>(bits >> (i * 8));
            transform(state, block.data());
            break;
        }
    }
    if (input.bad()) throw std::runtime_error("Error reading file for SHA-256: " + path.string());
    constexpr char hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(64);
    for (const auto word : state)
        for (int shift = 28; shift >= 0; shift -= 4) result.push_back(hex[(word >> shift) & 0x0fu]);
    return result;
}
}
