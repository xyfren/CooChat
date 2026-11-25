#pragma once

#include "common/Error.hpp"
#include "common/UserId.hpp"
#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>

#include <expected>
#include <string_view>

namespace Coo {

class IAccountsFacade {
public:
    virtual ~IAccountsFacade() = default;

    virtual drogon::Task<std::expected<UserId, Common::Error>> verifySession(
        std::string_view token) const = 0;

    virtual drogon::Task<bool> isUserActive(Common::ITransaction& transaction, UserId userId) const = 0;
};

} // конец Coo
