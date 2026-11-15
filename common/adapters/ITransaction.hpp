#pragma once

namespace Coo::Common {

class ITransaction {
public:
    // Если транзакцию так и не завершили, деструктор её откатит
    virtual ~ITransaction() = default;

    virtual void commit() = 0;
    virtual void rollback() = 0;
};

} // конец Coo::Common
