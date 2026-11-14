#include "UsersRepository.hpp"
#include "common/database/transaction/PqTransaction.hpp"

#include <pqxx/pqxx>

namespace Coo {

std::optional<UserId> UsersRepository::createProfile(
    Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto result = native.exec(R"(
        INSERT INTO public.users (username, display_name) VALUES ($1, $2)
        ON CONFLICT (lower(username COLLATE "C")) DO NOTHING
        RETURNING id
    )", pqxx::params{username, displayName});

    if (result.empty()) {
        return std::nullopt;
    }
    return result.front()[0].as<UserId>();
}

bool UsersRepository::isActive(Common::ITransaction& transaction, UserId userId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    return !native.exec(R"(
        SELECT 1 FROM public.users WHERE id = $1 AND is_active
    )", pqxx::params{userId}).empty();
}

} // namespace Coo
