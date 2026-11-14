#pragma once

#include "auth/domain/models/Credentials.hpp"
#include "common/adapters/ITransaction.hpp"

#include <optional>
#include <string_view>

namespace Coo {

class ICredentialsRepository {
public:
    virtual ~ICredentialsRepository() = default;

    virtual void insertCredentials(
        Common::ITransaction& transaction, UserId userId, std::string_view passwordHash) const = 0;
    [[nodiscard]] virtual std::optional<Credentials> findByUsername(
        Common::ITransaction& transaction, std::string_view username) const = 0;
};

} // namespace Coo
