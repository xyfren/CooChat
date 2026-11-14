#pragma once

#include "common/adapters/ITransaction.hpp"
#include "users/domain/models/UserId.hpp"

#include <optional>
#include <span>

namespace Coo {

class ISessionRepository {
public:
    virtual ~ISessionRepository() = default;

    virtual void insertSession(
        Common::ITransaction& transaction, UserId userId, std::span<const unsigned char> tokenHash) const = 0;
    [[nodiscard]] virtual std::optional<UserId> findSession(
        Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const = 0;
    virtual void deleteSession(
        Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const = 0;
};

} // namespace Coo
