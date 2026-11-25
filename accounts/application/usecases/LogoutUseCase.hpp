#pragma once

#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/ports/repositories/ISessionRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <expected>

namespace Coo {

class LogoutUseCase {
public:
    LogoutUseCase(Common::ITransactionManager& transactions, const ISessionRepository& sessions,
                  const AuthService& authService)
        : transactions_(transactions), sessions_(sessions), authService_(authService)
    {
    }

    drogon::Task<std::expected<void, Common::Error>> operator()(std::string_view token) const
    {
        const auto digest = authService_.hashToken(token);
        if (!digest) {
            co_return std::unexpected(Common::Error::InvalidSession);
        }

        auto transaction = co_await transactions_.begin();
        co_await sessions_.deleteSession(*transaction, *digest);
        co_await transaction->commit();
        co_return std::expected<void, Common::Error>{};
    }

private:
    Common::ITransactionManager& transactions_;
    const ISessionRepository& sessions_;
    const AuthService& authService_;
};

} // конец Coo
