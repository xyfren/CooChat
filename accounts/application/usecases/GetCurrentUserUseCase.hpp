#pragma once

#include "accounts/application/ports/repositories/IUsersRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <expected>
#include <utility>

namespace Coo {

class GetCurrentUserUseCase {
public:
    GetCurrentUserUseCase(Common::ITransactionManager& transactions, const IUsersRepository& users)
        : transactions_(transactions), users_(users)
    {
    }

    drogon::Task<std::expected<UserProfile, Common::Error>> operator()(UserId userId) const
    {
        auto transaction = co_await transactions_.begin(Common::TransactionMode::ReadOnly);
        auto profile = co_await users_.findActiveProfileById(*transaction, userId);
        if (!profile) {
            co_return std::unexpected(Common::Error::InvalidSession);
        }
        co_await transaction->commit();
        co_return std::move(*profile);
    }

private:
    Common::ITransactionManager& transactions_;
    const IUsersRepository& users_;
};

} // конец Coo
