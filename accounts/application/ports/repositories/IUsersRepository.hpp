#pragma once

#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>
#include "common/UserId.hpp"

#include <optional>
#include <string_view>

namespace Coo {

class IUsersRepository {
public:
    virtual ~IUsersRepository() = default;

    virtual drogon::Task<std::optional<UserId>> createProfile(Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const = 0;
    
    virtual drogon::Task<bool> isActive(Common::ITransaction& transaction, UserId userId) const = 0;
};

} // конец Coo
