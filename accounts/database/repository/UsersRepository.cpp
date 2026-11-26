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

drogon::Task<std::vector<UserProfile>> UsersRepository::findProfiles(
    Common::ITransaction& transaction, std::span<const UserId> userIds) const
{
    std::vector<UserProfile> profiles;
    if (userIds.empty()) {
        co_return profiles;
    }

    std::string ids = "{";
    for (const auto userId : userIds) {
        if (ids.size() > 1) {
            ids += ',';
        }
        ids += std::to_string(userId);
    }
    ids += '}';

    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto rows = co_await native.execSqlCoro(R"(
        SELECT COALESCE(u.id, 0) AS id, COALESCE(u.username, '') AS username,
               COALESCE(u.avatar_url, '') AS avatar_url
        FROM unnest($1::bigint[]) WITH ORDINALITY AS requested(id, ord)
        LEFT JOIN public.users AS u ON u.id = requested.id
        ORDER BY requested.ord
    )", ids);
    profiles.reserve(rows.size());
    for (const auto row : rows) {
        profiles.push_back({row["id"].as<UserId>(), row["username"].as<std::string>(),
                            row["avatar_url"].as<std::string>()});
    }
    co_return profiles;
}

} // конец Coo
