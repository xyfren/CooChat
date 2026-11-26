#pragma once

#include "accounts/application/ports/repositories/IUsersRepository.hpp"

namespace Coo {

class UsersRepository final : public IUsersRepository {
public:
    drogon::Task<std::optional<UserId>> createProfile(Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const override;

    drogon::Task<bool> isActive(Common::ITransaction& transaction, UserId userId) const override;

    drogon::Task<std::vector<UserProfile>> findProfiles(
        Common::ITransaction& transaction, std::span<const UserId> userIds) const override;
};

} // конец Coo
