#pragma once

#include "common/database/transaction/PqTransaction.hpp"
#include "users/domain/repositories/IUsersRepository.hpp"
#include "users/database/dao/UsersDao.hpp"

namespace Coo {

class UsersRepository final : public IUsersRepository {
public:
    [[nodiscard]] std::optional<UserId> createProfile(
        Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const override
    {
        auto& native = dynamic_cast<PqTransaction&>(transaction).native();
        return dao_.createProfile(native, username, displayName);
    }

    [[nodiscard]] bool isActive(Common::ITransaction& transaction, UserId userId) const override
    {
        auto& native = dynamic_cast<PqTransaction&>(transaction).native();
        return dao_.isActive(native, userId);
    }

private:
    UsersDao dao_;
};

} // namespace Coo
