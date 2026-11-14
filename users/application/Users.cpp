#include "users/Users.hpp"
#include "users/domain/repositories/IUsersRepository.hpp"

namespace Coo {

std::optional<UserId> Users::createProfile(
    Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const
{
    return repository_.createProfile(transaction, username, displayName);
}

bool Users::isActive(Common::ITransaction& transaction, UserId userId) const
{
    return repository_.isActive(transaction, userId);
}

} // namespace Coo
