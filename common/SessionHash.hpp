#pragma once

#include <sodium.h>

#include <array>
#include <optional>
#include <string_view>

namespace Coo {

using SessionHash = std::array<unsigned char, 32>;

namespace Common {

inline std::optional<SessionHash> hashSessionToken(std::string_view token)
{
    std::array<unsigned char, 32> secret{};
    if (token.size() != secret.size() * 2 ||
        sodium_hex2bin(secret.data(), secret.size(), token.data(), token.size(),
                       nullptr, nullptr, nullptr) != 0) {
        return std::nullopt;
    }

    SessionHash hash{};
    crypto_hash_sha256(hash.data(), secret.data(), secret.size());
    return hash;
}

} // конец Common
} // конец Coo
