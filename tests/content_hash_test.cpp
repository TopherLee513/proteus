#include "content_hash.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path() /
        ("proteus-content-hash-" + std::to_string(nonce) + ".bin");
    const auto check = [&](const std::string& data, const std::string& expected) {
        {
            std::ofstream output(path, std::ios::binary | std::ios::trunc);
            output.write(data.data(), static_cast<std::streamsize>(data.size()));
            if (!output) return false;
        }
        return proteus::host::file_sha256(path) == expected;
    };
    bool ok = check("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") &&
              check("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") &&
              check(std::string(100, 'a'), "2816597888e4a0d3a36b82b83316ab32680eb8f00f8cd3b904d681246d285a0e");
    std::error_code ignored;
    std::filesystem::remove(path, ignored);
    if (!ok) std::cerr << "SHA-256 test vector mismatch\n";
    return ok ? 0 : 1;
}
