#include "PostgresTransaction.hpp"

#include <stdexcept>
#include <utility>

namespace Coo {
namespace {

class CommitAwaiter : public drogon::CallbackAwaiter<bool> {
public:
    explicit CommitAwaiter(std::shared_ptr<drogon::orm::Transaction> transaction)
        : transaction_(std::move(transaction))
    {
    }

    void await_suspend(std::coroutine_handle<> continuation)
    {
        auto transaction = std::move(transaction_);
        transaction->setCommitCallback([this, continuation](bool committed) {
            setValue(committed);
            continuation.resume();
        });
    }

private:
    std::shared_ptr<drogon::orm::Transaction> transaction_;
};

} // конец безымянного пространства имён

PostgresTransaction::PostgresTransaction(std::shared_ptr<drogon::orm::Transaction> transaction)
    : transaction_(std::move(transaction))
{
}

PostgresTransaction::~PostgresTransaction()
{
    rollback();
}

drogon::Task<> PostgresTransaction::commit()
{
    if (!transaction_) {
        throw std::logic_error("Транзакция PostgreSQL уже завершена");
    }
    if (!(co_await CommitAwaiter{std::move(transaction_)})) {
        throw std::runtime_error("PostgreSQL не подтвердил COMMIT");
    }
}

void PostgresTransaction::rollback()
{
    if (transaction_) {
        transaction_->rollback();
        transaction_.reset();
    }
}

drogon::orm::Transaction& PostgresTransaction::native() const
{
    if (!transaction_) {
        throw std::logic_error("Транзакция PostgreSQL уже завершена");
    }
    return *transaction_;
}

} // конец Coo
