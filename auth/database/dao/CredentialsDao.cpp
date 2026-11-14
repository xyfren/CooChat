#include "CredentialsDao.hpp"

#include <pqxx/pqxx>

namespace Coo {

void CredentialsDao::insertCredentials(
    pqxx::transaction_base& transaction, UserId userId, std::string_view passwordHash) const
{
    transaction.exec(R"(
        INSERT INTO public.auth_credentials (user_id, password_hash) VALUES ($1, $2)
    )", pqxx::params{userId, passwordHash});
}

std::optional<Credentials> CredentialsDao::findByUsername(
    pqxx::transaction_base& transaction, std::string_view username) const
{
    const auto result = transaction.exec(R"(
        SELECT credentials.user_id, credentials.password_hash
        FROM public.auth_credentials AS credentials
        JOIN public.users AS users ON users.id = credentials.user_id
        WHERE lower(users.username COLLATE "C") = lower($1 COLLATE "C")
    )", pqxx::params{username});

    if (result.empty()) {
        return std::nullopt;
    }
    const auto row = result.front();
    return Credentials{row[0].as<UserId>(), row[1].as<std::string>()};
}

} // namespace Coo
