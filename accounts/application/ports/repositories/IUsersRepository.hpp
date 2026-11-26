#pragma once

#include "accounts/UserProfile.hpp"
#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>
#include "common/UserId.hpp"

#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Coo {

class IUsersRepository {
public:
    virtual ~IUsersRepository() = default;

    virtual drogon::Task<std::optional<UserId>> createProfile(Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const = 0;
    
    virtual drogon::Task<bool> isActive(Common::ITransaction& transaction, UserId userId) const = 0;

    virtual drogon::Task<std::vector<UserProfile>> findProfiles(
        Common::ITransaction& transaction, std::span<const UserId> userIds) const = 0;
};

} // конец Coo
