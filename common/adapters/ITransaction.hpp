#pragma once

namespace Coo::Common {

class ITransaction {
public:
    // При уничтожении незавершённая транзакция откатывается.
    virtual ~ITransaction() = default;

    virtual void commit() = 0;
    virtual void rollback() = 0;
};

} // namespace Coo::Common
