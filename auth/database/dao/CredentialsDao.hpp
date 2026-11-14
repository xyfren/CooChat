#pragma once

#include "auth/domain/models/Credentials.hpp"

#include <pqxx/types>

#include <optional>
#include <string_view>

namespace Coo {

class CredentialsDao {
public:
    void insertCredentials(
        pqxx::transaction_base& transaction, UserId userId, std::string_view passwordHash) const;
    [[nodiscard]] std::optional<Credentials> findByUsername(
        pqxx::transaction_base& transaction, std::string_view username) const;
};

} // namespace Coo
