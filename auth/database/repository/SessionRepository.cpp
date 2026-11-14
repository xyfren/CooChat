#include "SessionRepository.hpp"
#include "common/database/transaction/PqTransaction.hpp"

#include <pqxx/pqxx>

namespace Coo {

void SessionRepository::insertSession(
    Common::ITransaction& transaction, UserId userId, std::span<const unsigned char> tokenHash) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    native.exec(R"(
        INSERT INTO public.auth_sessions (token_hash, user_id, expires_at)
        VALUES ($1, $2, CURRENT_TIMESTAMP + interval '31 days')
    )", pqxx::params{pqxx::binary_cast(tokenHash), userId});
}

std::optional<UserId> SessionRepository::findSession(
    Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto result = native.exec(R"(
        SELECT user_id FROM public.auth_sessions
        WHERE token_hash = $1 AND expires_at > CURRENT_TIMESTAMP
    )", pqxx::params{pqxx::binary_cast(tokenHash)});

    if (result.empty()) {
        return std::nullopt;
    }
    return result.front()[0].as<UserId>();
}

void SessionRepository::deleteSession(
    Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    native.exec("DELETE FROM public.auth_sessions WHERE token_hash = $1",
                pqxx::params{pqxx::binary_cast(tokenHash)});
}

} // namespace Coo
