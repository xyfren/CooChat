#pragma once

#include "common/adapters/ITransaction.hpp"
#include "users/domain/models/UserId.hpp"

#include <optional>
#include <string_view>

namespace Coo {

class IUsersRepository;

class Users {
public:
    explicit Users(const IUsersRepository& repository) : repository_(repository) {}

    [[nodiscard]] std::optional<UserId> createProfile(
        Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const;
    [[nodiscard]] bool isActive(Common::ITransaction& transaction, UserId userId) const;

private:
    const IUsersRepository& repository_;
};

} // namespace Coo
