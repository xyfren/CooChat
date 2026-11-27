#pragma once

#include "accounts/UserProfile.hpp"
#include "common/UserId.hpp"
#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>

#include <cstdint>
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

    virtual drogon::Task<std::optional<UserProfile>> findActiveProfileById(
        Common::ITransaction& transaction, UserId userId) const = 0;

    virtual drogon::Task<std::vector<UserProfile>> findProfiles(
        Common::ITransaction& transaction, std::span<const UserId> userIds) const = 0;

    virtual drogon::Task<std::vector<UserProfile>> searchUsers(
        Common::ITransaction& transaction, UserId requesterId, std::string_view query,
        std::uint32_t limit, std::int64_t offset) const = 0;
};

} // конец Coo
