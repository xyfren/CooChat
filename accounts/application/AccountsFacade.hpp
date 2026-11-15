#pragma once

#include "accounts/IAccountsFacade.hpp"
#include "accounts/application/services/AuthService.hpp"

namespace Coo {

class AccountsFacade final : public IAccountsFacade {
public:
    explicit AccountsFacade(const AuthService& authService) : authService_(authService)
    {
    }

    [[nodiscard]] std::expected<UserId, Common::Error> verifySession(
        std::string_view token) const override
    {
        return authService_.verifySession(token);
    }

private:
    const AuthService& authService_;
};

} // конец Coo
