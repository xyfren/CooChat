#include "SessionsDao.hpp"

#include <pqxx/pqxx>

namespace Coo {

void SessionsDao::insertSession(
    pqxx::transaction_base& transaction, UserId userId, pqxx::bytes_view tokenHash) const
{
    transaction.exec(R"(
        INSERT INTO public.auth_sessions (token_hash, user_id, expires_at)
        VALUES ($1, $2, CURRENT_TIMESTAMP + interval '31 days')
    )", pqxx::params{tokenHash, userId});
}

std::optional<UserId> SessionsDao::findSession(
    pqxx::transaction_base& transaction, pqxx::bytes_view tokenHash) const
{
    const auto result = transaction.exec(R"(
        SELECT user_id FROM public.auth_sessions
        WHERE token_hash = $1 AND expires_at > CURRENT_TIMESTAMP
    )", pqxx::params{tokenHash});

    if (result.empty()) {
        return std::nullopt;
    }
    return result.front()[0].as<UserId>();
}

void SessionsDao::deleteSession(pqxx::transaction_base& transaction, pqxx::bytes_view tokenHash) const
{
    transaction.exec("DELETE FROM public.auth_sessions WHERE token_hash = $1", pqxx::params{tokenHash});
}

} // namespace Coo
