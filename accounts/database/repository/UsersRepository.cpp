#include "UsersRepository.hpp"
#include "common/database/transaction/PostgresTransaction.hpp"

namespace Coo {

static std::vector<UserProfile> readProfiles(const drogon::orm::Result& rows)
{
    std::vector<UserProfile> profiles;
    profiles.reserve(rows.size());
    for (const auto row : rows) {
        profiles.push_back({row["id"].as<UserId>(), row["username"].as<std::string>(),
                            row["avatar_url"].as<std::string>()});
    }
    return profiles;
}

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

drogon::Task<std::optional<UserProfile>> UsersRepository::findActiveProfileById(
    Common::ITransaction& transaction, UserId userId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto rows = co_await native.execSqlCoro(R"(
        SELECT id, username, COALESCE(avatar_url, '') AS avatar_url
        FROM public.users WHERE id = $1 AND is_active
    )", userId);

    if (rows.empty()) {
        co_return std::nullopt;
    }
    const auto row = rows.front();
    co_return UserProfile{row["id"].as<UserId>(), row["username"].as<std::string>(),
                          row["avatar_url"].as<std::string>()};
}

drogon::Task<std::vector<UserProfile>> UsersRepository::findProfiles(
    Common::ITransaction& transaction, std::span<const UserId> userIds) const
{
    if (userIds.empty()) {
        co_return std::vector<UserProfile>{};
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
    co_return readProfiles(rows);
}

drogon::Task<std::vector<UserProfile>> UsersRepository::searchUsers(
    Common::ITransaction& transaction, UserId requesterId, std::string_view query,
    std::uint32_t limit, std::int64_t offset) const
{
    std::string pattern = "%";
    for (const char ch : query) {
        if (ch == '%' || ch == '_' || ch == '\\') {
            pattern += '\\';
        }
        pattern += ch;
    }
    pattern += '%';

    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto rows = co_await native.execSqlCoro(R"(
        SELECT id, username, COALESCE(avatar_url, '') AS avatar_url
        FROM public.users
        WHERE is_active AND id <> $2 AND username COLLATE "C" ILIKE $1 ESCAPE E'\\'
        ORDER BY username COLLATE "C"
        LIMIT $3 OFFSET $4
    )", pattern, requesterId, static_cast<std::int64_t>(limit), offset);
    co_return readProfiles(rows);
}

} // конец Coo
