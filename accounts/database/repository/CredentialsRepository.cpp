#include "CredentialsRepository.hpp"
#include "common/database/transaction/PostgresTransaction.hpp"

namespace Coo {

drogon::Task<> CredentialsRepository::insertCredentials(
    Common::ITransaction& transaction, UserId userId, std::string_view passwordHash) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    co_await native.execSqlCoro(R"(
        INSERT INTO public.credentials (user_id, password_hash) VALUES ($1, $2)
    )", userId, passwordHash);
}

drogon::Task<std::optional<Credentials>> CredentialsRepository::findByUsername(
    Common::ITransaction& transaction, std::string_view username) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto result = co_await native.execSqlCoro(R"(
        SELECT credentials.user_id, credentials.password_hash
        FROM public.credentials
        JOIN public.users AS users ON users.id = credentials.user_id
        WHERE lower(users.username COLLATE "C") = lower($1 COLLATE "C")
    )", username);

    if (result.empty()) {
        co_return std::nullopt;
    }
    const auto row = result.front();
    co_return Credentials{row[0].as<UserId>(), row[1].as<std::string>()};
}

} // конец Coo
