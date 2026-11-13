#include "PostgresDatabase.hpp"

#include <utility>

namespace coochat::postgresql {

PostgresDatabase::PostgresDatabase(std::string connectionString, std::size_t poolSize)
    : connectionString_(std::move(connectionString))
{
    pool_.reserve(poolSize);
    for (std::size_t i = 0; i < poolSize; ++i) {
        pool_.push_back(std::make_unique<pqxx::connection>(connectionString_));
    }
}

PostgresDatabase::Connection PostgresDatabase::getConnection()
{
    Connection pooled(nullptr, [this](pqxx::connection* raw) {
        const std::lock_guard lock(poolMutex_);
        pool_.emplace_back(raw);
    });
    {
        const std::lock_guard lock(poolMutex_);
        if (!pool_.empty()) {
            pooled.reset(pool_.back().release());
            pool_.pop_back();
        }
    }

    if (pooled) {
        if (!pooled->is_open()) {
            auto replacement = std::make_unique<pqxx::connection>(connectionString_);
            delete pooled.release();
            pooled.reset(replacement.release());
        }
        return pooled;
    }

    // Временное подключение закрывается при возврате и не увеличивает пул.
    Connection temporary(nullptr, [](pqxx::connection* connection) { delete connection; });
    temporary.reset(new pqxx::connection(connectionString_));
    return temporary;
}

} // namespace coochat::postgresql
