#include "PostgresDatabase.hpp"

#include "transaction/PostgresTransaction.hpp"

#include <drogon/HttpAppFramework.h>

#include <utility>

namespace Coo {

drogon::Task<std::unique_ptr<Common::ITransaction>> PostgresDatabase::begin(Common::TransactionMode mode)
{
    auto client = drogon::app().getFastDbClient();
    auto native = co_await client->newTransactionCoro();
    auto transaction = std::make_unique<PostgresTransaction>(std::move(native));
    const auto setting = mode == Common::TransactionMode::ReadOnly
        ? "SET TRANSACTION READ ONLY"
        : "SET TRANSACTION READ WRITE";
    co_await transaction->native().execSqlCoro(setting);
    co_return transaction;
}

} // конец Coo
