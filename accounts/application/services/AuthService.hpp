#pragma once

#include "accounts/application/dtos/AuthRequestDto.hpp"
#include "accounts/domain/models/Credentials.hpp"
#include "accounts/domain/models/Session.hpp"
#include "accounts/application/ports/repositories/ISessionRepository.hpp"
#include "accounts/application/ports/repositories/IUsersRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <drogon/utils/coroutine.h>
#include <glaze/util/parse.hpp>
#include <sodium.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <expected>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace Coo {

class AuthService {
    using SessionSecret = std::array<unsigned char, 32>;
    using SessionDigest = std::array<unsigned char, crypto_hash_sha256_BYTES>;

public:
    AuthService(Common::ITransactionManager& transactions, const IUsersRepository& users,
                const ISessionRepository& sessions)
        : dummyPasswordHash_(hashPassword("unused login verification password")),
          transactions_(transactions), users_(users), sessions_(sessions)
    {
    }

    std::optional<Common::Error> validateRegistration(
        const RegisterRequestDto& input, std::string_view displayName) const
    {
        using enum Common::Error;

        if (input.username.size() < 5 || input.username.size() > 31) {
            return InvalidUsernameLength;
        }
        if (!isLetter(input.username.front()) || !std::ranges::all_of(input.username, [](unsigned char character) {
                return isLetter(character) || std::isdigit(character) || character == '_';
            })) {
            return InvalidUsernameCharacters;
        }
        if (displayName.size() > 512 || displayName.find('\0') != std::string_view::npos ||
            displayName.find_first_not_of(" \t\r\n\v\f") == std::string_view::npos ||
            !glz::validate_utf8(displayName.data(), displayName.size())) {
            return InvalidDisplayName;
        }
        if (input.password.size() > 127 * 4) {
            return InvalidPasswordLength;
        }
        if (!glz::validate_utf8(input.password.data(), input.password.size())) {
            return InvalidPasswordCharacters;
        }
        const auto codePoints = std::ranges::count_if(input.password, [](unsigned char byte) {
            return (byte & 0xc0) != 0x80;
        });
        if (codePoints < 10 || codePoints > 127) {
            return InvalidPasswordLength;
        }
        if (std::ranges::all_of(input.password, [](unsigned char character) {
                return std::isdigit(character);
            })) {
            return PasswordOnlyDigits;
        }
        return std::nullopt;
    }

    std::optional<Common::Error> validateLogin(const LoginRequestDto& input) const
    {
        if (input.password.size() > 127 * 4 || input.username.size() > 31 ||
            input.username.find('\0') != std::string::npos) {
            return Common::Error::InvalidCredentials;
        }

        return std::nullopt;
    }

    static std::string hashPassword(std::string_view password)
    {
        static const int status = sodium_init();
        if (status < 0) {
            throw std::runtime_error("Не получилось запустить libsodium");
        }

        std::array<char, crypto_pwhash_STRBYTES> hash{};
        if (crypto_pwhash_str_alg(hash.data(), password.data(), password.size(),
                                 crypto_pwhash_OPSLIMIT_INTERACTIVE, crypto_pwhash_MEMLIMIT_INTERACTIVE,
                                 crypto_pwhash_ALG_ARGON2ID13) != 0) {
            throw std::runtime_error("Не получилось посчитать хеш пароля");
        }
        return hash.data();
    }

    bool verifyPassword(std::string_view password,
                                      const std::optional<Credentials>& credentials) const
    {
        // Даже если аккаунта нет, запускаем проверку Argon2id, чтобы усложнить
        // поиск аккаунтов по времени ответа
        // Без аккаунта войти не получится
        const auto& hash = credentials ? credentials->passwordHash : dummyPasswordHash_;
        const bool matches = crypto_pwhash_str_verify(hash.c_str(), password.data(), password.size()) == 0;
        return matches && credentials.has_value();
    }

    drogon::Task<Session> issueSession(Common::ITransaction& transaction, UserId userId) const
    {
        SessionSecret secret{};
        randombytes_buf(secret.data(), secret.size());
        const auto digest = hashSecret(secret);
        std::array<char, secret.size() * 2 + 1> token{};
        sodium_bin2hex(token.data(), token.size(), secret.data(), secret.size());
        co_await sessions_.insertSession(transaction, userId, digest);
        co_return Session{token.data()};
    }

    std::optional<SessionDigest> hashToken(std::string_view token) const
    {
        SessionSecret secret{};
        if (token.size() != secret.size() * 2 ||
            sodium_hex2bin(secret.data(), secret.size(), token.data(), token.size(),
                           nullptr, nullptr, nullptr) != 0) {
            return std::nullopt;
        }
        return hashSecret(secret);
    }

    drogon::Task<std::expected<UserId, Common::Error>> verifySession(std::string_view token) const
    {
        const auto digest = hashToken(token);
        if (!digest) {
            co_return std::unexpected(Common::Error::InvalidSession);
        }

        auto transaction = co_await transactions_.begin(Common::TransactionMode::ReadOnly);
        const auto userId = co_await sessions_.findSession(*transaction, *digest);
        if (!userId || !(co_await users_.isActive(*transaction, *userId))) {
            co_return std::unexpected(Common::Error::InvalidSession);
        }
        co_return *userId;
    }

private:
    static bool isLetter(unsigned char value)
    {
        return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
    }

    static SessionDigest hashSecret(const SessionSecret& secret)
    {
        SessionDigest digest{};
        crypto_hash_sha256(digest.data(), secret.data(), secret.size());
        return digest;
    }

    std::string dummyPasswordHash_;
    Common::ITransactionManager& transactions_;
    const IUsersRepository& users_;
    const ISessionRepository& sessions_;
};

} // конец Coo
