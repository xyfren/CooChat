#pragma once

#include "common/adapters/ITransactionManager.hpp"
#include "common/database/PostgresDatabase.hpp"

#include <memory>
#include <utility>

namespace Coo {

class PqTransaction final : public Common::ITransaction {
public:
    PqTransaction(PostgresDatabase::Connection connection, Common::TransactionMode mode)
        : connection_(std::move(connection))
    {
        if (mode == Common::TransactionMode::ReadOnly) {
            transaction_ = std::make_unique<pqxx::read_transaction>(*connection_);
        } else {
            transaction_ = std::make_unique<pqxx::work>(*connection_);
        }
    }

    void commit() override { transaction_->commit(); }
    void rollback() override { transaction_->abort(); }

    [[nodiscard]] pqxx::transaction_base& native() noexcept { return *transaction_; }

private:
    PostgresDatabase::Connection connection_;
    std::unique_ptr<pqxx::transaction_base> transaction_;
};

} // namespace Coo
