#pragma once

#include "PqTransaction.hpp"

namespace Coo {

class PqTransactionManager final : public Common::ITransactionManager {
public:
    explicit PqTransactionManager(PostgresDatabase& database) : database_(database) {}

    [[nodiscard]] std::unique_ptr<Common::ITransaction> begin(
        Common::TransactionMode mode = Common::TransactionMode::ReadWrite) override
    {
        return std::make_unique<PqTransaction>(database_.getConnection(), mode);
    }

private:
    PostgresDatabase& database_;
};

} // namespace Coo
