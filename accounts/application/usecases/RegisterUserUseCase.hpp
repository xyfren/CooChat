#pragma once

#include "accounts/application/dtos/AuthRequestDto.hpp"
#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/ports/repositories/ICredentialsRepository.hpp"
#include "accounts/application/ports/repositories/IUsersRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <expected>

namespace Coo {

class RegisterUserUseCase {
public:
    RegisterUserUseCase(Common::ITransactionManager& transactions, const IUsersRepository& users,
                        const ICredentialsRepository& credentials,
                        const AuthService& authService)
        : transactions_(transactions), users_(users), credentials_(credentials), authService_(authService)
    {
    }

    drogon::Task<std::expected<Session, Common::Error>> operator()(const RegisterRequestDto& input) const
    {
        const auto& displayName = input.displayName ? *input.displayName : input.username;
        if (const auto error = authService_.validateRegistration(input, displayName)) {
            co_return std::unexpected(*error);
        }

        const auto passwordHash = AuthService::hashPassword(input.password);
        auto transaction = co_await transactions_.begin();
        const auto userId = co_await users_.createProfile(*transaction, input.username, displayName);
        if (!userId) {
            transaction->rollback();
            co_return std::unexpected(Common::Error::AccountExists);
        }

        co_await credentials_.insertCredentials(*transaction, *userId, passwordHash);
        auto session = co_await authService_.issueSession(*transaction, *userId);
        co_await transaction->commit();
        co_return session;
    }

private:
    Common::ITransactionManager& transactions_;
    const IUsersRepository& users_;
    const ICredentialsRepository& credentials_;
    const AuthService& authService_;
};

} // конец Coo
