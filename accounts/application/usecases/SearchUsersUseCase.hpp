#pragma once

#include "accounts/application/ports/repositories/IUsersRepository.hpp"
#include "common/adapters/ITransactionManager.hpp"

namespace Coo {

class SearchUsersUseCase {
public:
    SearchUsersUseCase(Common::ITransactionManager& transactions, const IUsersRepository& users)
        : transactions_(transactions), users_(users)
    {
    }

    drogon::Task<std::vector<UserProfile>> operator()(
        UserId requesterId, std::string_view query, std::uint32_t limit, std::int64_t offset) const
    {
        auto transaction = co_await transactions_.begin(Common::TransactionMode::ReadOnly);
        auto users = co_await users_.searchUsers(*transaction, requesterId, query, limit, offset);
        co_await transaction->commit();
        co_return users;
    }

private:
    Common::ITransactionManager& transactions_;
    const IUsersRepository& users_;
};

} // конец Coo
