#pragma once

#include "common/adapters/ITransaction.hpp"
#include "users/domain/models/UserId.hpp"

#include <optional>
#include <string_view>

namespace Coo {

class IUsersRepository {
public:
    virtual ~IUsersRepository() = default;

    [[nodiscard]] virtual std::optional<UserId> createProfile(
        Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const = 0;
    [[nodiscard]] virtual bool isActive(Common::ITransaction& transaction, UserId userId) const = 0;
};

} // namespace Coo
