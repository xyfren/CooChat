#pragma once

#include "accounts/domain/models/Credentials.hpp"
#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>

#include <optional>
#include <string_view>

namespace Coo {

class ICredentialsRepository {
public:
    virtual ~ICredentialsRepository() = default;

    virtual drogon::Task<> insertCredentials(Common::ITransaction& transaction, UserId userId, std::string_view passwordHash) const = 0;
    
    virtual drogon::Task<std::optional<Credentials>> findByUsername(Common::ITransaction& transaction, std::string_view username) const = 0;
};

} // конец Coo
