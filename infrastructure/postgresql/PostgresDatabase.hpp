#pragma once

#include <pqxx/pqxx>

#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace coochat::postgresql {

class PostgresDatabase {
public:
    using Connection = std::unique_ptr<pqxx::connection, std::function<void(pqxx::connection*)>>;

    explicit PostgresDatabase(std::string connectionString, std::size_t poolSize = 10);

    // Подключение нужно вернуть до уничтожения пула.
    [[nodiscard]] Connection getConnection();

private:
    std::string connectionString_;
    std::vector<std::unique_ptr<pqxx::connection>> pool_;
    std::mutex poolMutex_;
};

} // namespace coochat::postgresql
