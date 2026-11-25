#pragma once

#include "ITransaction.hpp"

#include <memory>

namespace Coo::Common {

enum class TransactionMode {
    ReadWrite,
    ReadOnly,
};

class ITransactionManager {
public:
    virtual ~ITransactionManager() = default;

    virtual drogon::Task<std::unique_ptr<ITransaction>> begin(TransactionMode mode = TransactionMode::ReadWrite) = 0;
};

} // конец Coo::Common
