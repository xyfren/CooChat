#pragma once

#include "common/adapters/ITransaction.hpp"
#include "common/UserId.hpp"

#include <optional>
#include <string_view>

namespace Coo {

class IUsersRepository {
public:
    virtual ~IUsersRepository() = default;

    virtual std::optional<UserId> createProfile(
        Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const = 0;
    virtual bool isActive(Common::ITransaction& transaction, UserId userId) const = 0;
};

} // конец Coo
