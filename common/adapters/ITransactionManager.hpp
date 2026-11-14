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

    [[nodiscard]] virtual std::unique_ptr<ITransaction> begin(
        TransactionMode mode = TransactionMode::ReadWrite) = 0;
};

} // namespace Coo::Common
