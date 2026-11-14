#include "UsersDao.hpp"

#include <pqxx/pqxx>

namespace Coo {

std::optional<UserId> UsersDao::createProfile(
    pqxx::transaction_base& transaction, std::string_view username, std::string_view displayName) const
{
    const auto result = transaction.exec(R"(
        INSERT INTO public.users (username, display_name) VALUES ($1, $2)
        ON CONFLICT (lower(username COLLATE "C")) DO NOTHING
        RETURNING id
    )", pqxx::params{username, displayName});

    if (result.empty()) {
        return std::nullopt;
    }
    return result.front()[0].as<UserId>();
}

bool UsersDao::isActive(pqxx::transaction_base& transaction, UserId userId) const
{
    return !transaction.exec(R"(
        SELECT 1 FROM public.users WHERE id = $1 AND is_active
    )", pqxx::params{userId}).empty();
}

} // namespace Coo
