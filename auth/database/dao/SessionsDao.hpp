#pragma once

#include "users/domain/models/UserId.hpp"

#include <pqxx/types>

#include <optional>

namespace Coo {

class SessionsDao {
public:
    void insertSession(pqxx::transaction_base& transaction, UserId userId, pqxx::bytes_view tokenHash) const;
    [[nodiscard]] std::optional<UserId> findSession(
        pqxx::transaction_base& transaction, pqxx::bytes_view tokenHash) const;
    void deleteSession(pqxx::transaction_base& transaction, pqxx::bytes_view tokenHash) const;
};

} // namespace Coo
