#pragma once

#include <filesystem>
#include <string>

namespace proteus::host {
/** Return the lowercase SHA-256 digest of a regular file. */
std::string file_sha256(const std::filesystem::path& path);
}
