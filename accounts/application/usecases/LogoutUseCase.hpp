#pragma once

#include "accounts/application/services/AuthService.hpp"
#include "accounts/domain/repositories/ISessionRepository.hpp"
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

    [[nodiscard]] std::expected<void, Common::Error> operator()(std::string_view token) const
    {
        const auto digest = authService_.hashToken(token);
        if (!digest) {
            return std::unexpected(Common::Error::InvalidSession);
        }

        auto transaction = transactions_.begin();
        sessions_.deleteSession(*transaction, *digest);
        transaction->commit();
        return {};
    }

private:
    Common::ITransactionManager& transactions_;
    const ISessionRepository& sessions_;
    const AuthService& authService_;
};

} // конец Coo
