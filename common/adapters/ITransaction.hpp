#pragma once

#include <drogon/utils/coroutine.h>

namespace Coo::Common {

class ITransaction {
public:
    // aктивная транзакция откатывается при уничтожении
    virtual ~ITransaction() = default;

    virtual drogon::Task<> commit() = 0;
    virtual void rollback() = 0;
};

} // конец Coo::Common
