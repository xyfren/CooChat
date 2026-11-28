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

    drogon::Task<std::expected<AuthenticatedSession, Common::Error>> verifySession(
        std::string_view token) const override
    {
        return authService_.verifySession(token);
    }

    drogon::Task<std::expected<AuthenticatedSession, Common::Error>> verifySession(
        SessionHash hash) const override
    {
        return authService_.verifySession(hash);
    }

    drogon::Task<bool> isUserActive(Common::ITransaction& transaction, UserId userId) const override
    {
        return users_.isActive(transaction, userId);
    }

    drogon::Task<std::vector<UserProfile>> findProfiles(
        Common::ITransaction& transaction, std::span<const UserId> userIds) const override
    {
        return users_.findProfiles(transaction, userIds);
    }

private:
    const AuthService& authService_;
    const IUsersRepository& users_;
};

} // конец Coo
