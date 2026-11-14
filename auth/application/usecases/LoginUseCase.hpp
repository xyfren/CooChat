#pragma once

#include "auth/application/AuthService.hpp"
#include "auth/application/dtos/AuthRequestDto.hpp"
#include "auth/domain/repositories/ICredentialsRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"
#include "users/Users.hpp"

#include <expected>

namespace Coo {

class LoginUseCase {
public:
    LoginUseCase(Common::ITransactionManager& transactions, const Users& users,
                 const ICredentialsRepository& credentials,
                 const AuthService& authService)
        : transactions_(transactions), users_(users), credentials_(credentials), authService_(authService)
    {
    }

    [[nodiscard]] std::expected<Session, Common::Error> operator()(const LoginRequestDto& input) const
    {
        if (const auto error = authService_.validateLogin(input)) {
            return std::unexpected(*error);
        }

        const auto credentials = findCredentials(input.username);
        if (!authService_.verifyPassword(input.password, credentials)) {
            return std::unexpected(Common::Error::InvalidCredentials);
        }

        auto transaction = transactions_.begin();
        if (!users_.isActive(*transaction, credentials->userId)) {
            return std::unexpected(Common::Error::InvalidCredentials);
        }
        auto session = authService_.issueSession(*transaction, credentials->userId);
        transaction->commit();
        return session;
    }

private:
    std::optional<Credentials> findCredentials(std::string_view username) const
    {
        auto transaction = transactions_.begin(Common::TransactionMode::ReadOnly);
        return credentials_.findByUsername(*transaction, username);
    }

    Common::ITransactionManager& transactions_;
    const Users& users_;
    const ICredentialsRepository& credentials_;
    const AuthService& authService_;
};

} // namespace Coo
