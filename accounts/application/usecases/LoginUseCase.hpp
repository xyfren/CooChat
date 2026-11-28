#pragma once

#include "accounts/application/AuthInput.hpp"
#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/services/PasswordHasher.hpp"
#include "accounts/application/ports/repositories/ICredentialsRepository.hpp"
#include "accounts/application/ports/repositories/IUsersRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <expected>

namespace Coo {

class LoginUseCase {
public:
    LoginUseCase(Common::ITransactionManager& transactions, const IUsersRepository& users,
                 const ICredentialsRepository& credentials,
                 const AuthService& authService, const PasswordHasher& passwords)
        : transactions_(transactions), users_(users), credentials_(credentials), authService_(authService),
          passwords_(passwords)
    {
    }

    drogon::Task<std::expected<Session, Common::Error>> operator()(const LoginInput& input) const
    {
        if (const auto error = authService_.validateLogin(input)) {
            co_return std::unexpected(*error);
        }

        const auto credentials = co_await findCredentials(input.username);
        const auto verified = co_await passwords_.verify(input.password, credentials.transform(
            [](const Credentials& value) { return value.passwordHash; }));
        if (!verified) {
            co_return std::unexpected(verified.error());
        }
        if (!*verified) {
            co_return std::unexpected(Common::Error::InvalidCredentials);
        }

        auto transaction = co_await transactions_.begin();
        if (!(co_await users_.isActive(*transaction, credentials->userId))) {
            co_return std::unexpected(Common::Error::InvalidCredentials);
        }
        auto session = co_await authService_.issueSession(*transaction, credentials->userId);
        co_await transaction->commit();
        co_return session;
    }

private:
    drogon::Task<std::optional<Credentials>> findCredentials(std::string_view username) const
    {
        auto transaction = co_await transactions_.begin(Common::TransactionMode::ReadOnly);
        auto credentials = co_await credentials_.findByUsername(*transaction, username);
        co_await transaction->commit();
        co_return credentials;
    }

    Common::ITransactionManager& transactions_;
    const IUsersRepository& users_;
    const ICredentialsRepository& credentials_;
    const AuthService& authService_;
    const PasswordHasher& passwords_;
};

} // конец Coo
