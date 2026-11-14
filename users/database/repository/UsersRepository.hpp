#pragma once

#include "users/domain/repositories/IUsersRepository.hpp"

namespace Coo {

class UsersRepository final : public IUsersRepository {
public:
    [[nodiscard]] std::optional<UserId> createProfile(
        Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const override;

    [[nodiscard]] bool isActive(Common::ITransaction& transaction, UserId userId) const override;
};

} // namespace Coo
