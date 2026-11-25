#pragma once

#include "accounts/IAccountsFacade.hpp"
#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/ports/repositories/IUsersRepository.hpp"

namespace Coo {

class AccountsFacade final : public IAccountsFacade {
public:
    AccountsFacade(const AuthService& authService, const IUsersRepository& users)
        : authService_(authService), users_(users)
    {
    }

    drogon::Task<std::expected<UserId, Common::Error>> verifySession(
        std::string_view token) const override
    {
        return authService_.verifySession(token);
    }

    drogon::Task<bool> isUserActive(Common::ITransaction& transaction, UserId userId) const override
    {
        return users_.isActive(transaction, userId);
    }

private:
    const AuthService& authService_;
    const IUsersRepository& users_;
};

} // конец Coo
