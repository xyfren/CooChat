#pragma once

#include "common/adapters/ITransaction.hpp"

#include <drogon/orm/DbClient.h>

#include <memory>

namespace Coo {

class PostgresTransaction final : public Common::ITransaction {
public:
    explicit PostgresTransaction(std::shared_ptr<drogon::orm::Transaction> transaction);
    ~PostgresTransaction() override;

    drogon::Task<> commit() override;
    void rollback() override;

    drogon::orm::Transaction& native() const;

private:
    std::shared_ptr<drogon::orm::Transaction> transaction_;
};

} // конец Coo
