#pragma once

#include "common/adapters/ITransactionManager.hpp"

namespace Coo {

class PostgresDatabase final : public Common::ITransactionManager {
public:
    drogon::Task<std::unique_ptr<Common::ITransaction>> begin(
        Common::TransactionMode mode = Common::TransactionMode::ReadWrite) override;
};

} // конец Coo
