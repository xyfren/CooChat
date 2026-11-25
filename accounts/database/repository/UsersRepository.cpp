#include "UsersRepository.hpp"
#include "common/database/transaction/PostgresTransaction.hpp"

namespace Coo {

drogon::Task<std::optional<UserId>> UsersRepository::createProfile(
    Common::ITransaction& transaction, std::string_view username, std::string_view displayName) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto result = co_await native.execSqlCoro(R"(
        INSERT INTO public.users (username, display_name) VALUES ($1, $2)
        ON CONFLICT (lower(username COLLATE "C")) DO NOTHING
        RETURNING id
    )", username, displayName);

    if (result.empty()) {
        co_return std::nullopt;
    }
    co_return result.front()[0].as<UserId>();
}

drogon::Task<bool> UsersRepository::isActive(Common::ITransaction& transaction, UserId userId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    co_return !(co_await native.execSqlCoro(R"(
        SELECT 1 FROM public.users WHERE id = $1 AND is_active
    )", userId)).empty();
}

} // конец Coo
