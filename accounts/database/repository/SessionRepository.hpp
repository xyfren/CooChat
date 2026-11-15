#pragma once

#include "accounts/domain/repositories/ISessionRepository.hpp"

namespace Coo {

class SessionRepository final : public ISessionRepository {
public:
    void insertSession(
        Common::ITransaction& transaction, UserId userId, std::span<const unsigned char> tokenHash) const override;

    [[nodiscard]] std::optional<UserId> findSession(
        Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const override;

    void deleteSession(
        Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const override;
};

} // конец Coo
