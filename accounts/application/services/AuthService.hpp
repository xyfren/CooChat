#pragma once

#include "accounts/application/AuthInput.hpp"
#include "accounts/domain/models/Session.hpp"
#include "accounts/application/ports/repositories/ISessionRepository.hpp"
#include "accounts/application/ports/repositories/IUsersRepository.hpp"
#include "common/Error.hpp"
#include "common/AuthenticatedSession.hpp"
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
    static_assert(SessionHash{}.size() == crypto_hash_sha256_BYTES);

public:
    AuthService(Common::ITransactionManager& transactions, const IUsersRepository& users,
                const ISessionRepository& sessions)
        : transactions_(transactions), users_(users), sessions_(sessions)
    {
        if (sodium_init() < 0) {
            throw std::runtime_error("Не получилось запустить libsodium");
        }
    }

    std::optional<Common::Error> validateRegistration(
        const RegisterUserInput& input, std::string_view displayName) const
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

    std::optional<Common::Error> validateLogin(const LoginInput& input) const
    {
        if (input.password.size() > 127 * 4 || input.username.size() > 31 ||
            input.username.find('\0') != std::string::npos) {
            return Common::Error::InvalidCredentials;
        }

        return std::nullopt;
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

    drogon::Task<std::expected<AuthenticatedSession, Common::Error>> verifySession(SessionHash hash) const
    {
        auto transaction = co_await transactions_.begin(Common::TransactionMode::ReadOnly);
        const auto session = co_await sessions_.findSession(*transaction, hash);
        if (!session) {
            co_return std::unexpected(Common::Error::InvalidSession);
        }
        const auto& [userId, expiresAt] = *session;
        if (!(co_await users_.isActive(*transaction, userId))) {
            co_return std::unexpected(Common::Error::InvalidSession);
        }
        co_await transaction->commit();
        co_return AuthenticatedSession{userId, hash, expiresAt};
    }

        drogon::Task<std::expected<AuthenticatedSession, Common::Error>> verifySession(std::string_view token) const
    {
        const auto hash = Common::hashSessionToken(token);
        if (!hash) {
            co_return std::unexpected(Common::Error::InvalidSession);
        }

        co_return co_await verifySession(*hash);
    }

private:
    static bool isLetter(unsigned char value)
    {
        return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
    }

    static SessionHash hashSecret(const SessionSecret& secret)
    {
        SessionHash digest{};
        crypto_hash_sha256(digest.data(), secret.data(), secret.size());
        return digest;
    }

    Common::ITransactionManager& transactions_;
    const IUsersRepository& users_;
    const ISessionRepository& sessions_;
};

} // конец Coo
