#pragma once

#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>
#include "common/UserId.hpp"
#include "common/TimePoint.hpp"

#include <optional>
#include <span>
#include <utility>

namespace Coo {

class ISessionRepository {
public:
    virtual ~ISessionRepository() = default;

    virtual drogon::Task<> insertSession(Common::ITransaction& transaction, UserId userId, std::span<const unsigned char> tokenHash) const = 0;
    
    virtual drogon::Task<std::optional<std::pair<UserId, TimePoint>>> findSession(Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const = 0;
    
    virtual drogon::Task<> deleteSession(Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const = 0;
};

} // конец Coo
