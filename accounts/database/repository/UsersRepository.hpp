#pragma once

#include "accounts/domain/repositories/IUsersRepository.hpp"

namespace Coo {

class UsersRepository final : public IUsersRepository {
public:
    std::optional<UserId> createProfile(
        Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const override;

    bool isActive(Common::ITransaction& transaction, UserId userId) const override;
};

} // конец Coo
