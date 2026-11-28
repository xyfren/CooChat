#pragma once

#include "UserProfile.hpp"
#include "common/Error.hpp"
#include "common/AuthenticatedSession.hpp"
#include "common/UserId.hpp"
#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>

#include <expected>
#include <span>
#include <string_view>
#include <vector>

namespace Coo {

class IAccountsFacade {
public:
    virtual ~IAccountsFacade() = default;

    virtual drogon::Task<std::expected<AuthenticatedSession, Common::Error>> verifySession(
        std::string_view token) const = 0;

    virtual drogon::Task<std::expected<AuthenticatedSession, Common::Error>> verifySession(
        SessionHash hash) const = 0;

    virtual drogon::Task<bool> isUserActive(Common::ITransaction& transaction, UserId userId) const = 0;

    // один элемент на каждый входной ID, в том же порядке
    virtual drogon::Task<std::vector<UserProfile>> findProfiles(
        Common::ITransaction& transaction, std::span<const UserId> userIds) const = 0;
};

} // конец Coo
