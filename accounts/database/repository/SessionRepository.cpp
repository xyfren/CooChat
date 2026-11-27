#include "SessionRepository.hpp"
#include "common/database/transaction/PostgresTransaction.hpp"

#include <utility>
#include <vector>

namespace Coo {

drogon::Task<> SessionRepository::insertSession(
    Common::ITransaction& transaction, UserId userId, std::span<const unsigned char> tokenHash) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    std::vector<char> digest(tokenHash.begin(), tokenHash.end());
    co_await native.execSqlCoro(R"(
        INSERT INTO public.sessions (token_hash, user_id, expires_at)
        VALUES ($1, $2, CURRENT_TIMESTAMP + interval '31 days')
    )", std::move(digest), userId);
}

drogon::Task<std::optional<std::pair<UserId, TimePoint>>> SessionRepository::findSession(
    Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    std::vector<char> digest(tokenHash.begin(), tokenHash.end());
    const auto result = co_await native.execSqlCoro(R"(
        SELECT user_id, (EXTRACT(EPOCH FROM expires_at) * 1000000)::bigint AS expires_us
        FROM public.sessions
        WHERE token_hash = $1 AND expires_at > CURRENT_TIMESTAMP
    )", std::move(digest));

    if (result.empty()) {
        co_return std::nullopt;
    }
    const auto row = result.front();
    co_return std::pair{row["user_id"].as<UserId>(), timePointFromUnixMicroseconds(row["expires_us"].as<std::int64_t>())};
}

drogon::Task<> SessionRepository::deleteSession(
    Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    std::vector<char> digest(tokenHash.begin(), tokenHash.end());
    co_await native.execSqlCoro("DELETE FROM public.sessions WHERE token_hash = $1",
                std::move(digest));
}

} // конец Coo
