#pragma once

#include "users/domain/models/UserId.hpp"

#include <pqxx/types>

#include <optional>
#include <string_view>

namespace Coo {

class UsersDao {
public:
    [[nodiscard]] std::optional<UserId> createProfile(
        pqxx::transaction_base& transaction, std::string_view username, std::string_view displayName) const;
    [[nodiscard]] bool isActive(pqxx::transaction_base& transaction, UserId userId) const;
};

} // namespace Coo
