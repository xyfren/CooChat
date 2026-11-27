#pragma once

#include "accounts/application/ports/repositories/ISessionRepository.hpp"

namespace Coo {

class SessionRepository final : public ISessionRepository {
public:
    drogon::Task<> insertSession(Common::ITransaction& transaction, UserId userId, std::span<const unsigned char> tokenHash) const override;

    drogon::Task<std::optional<std::pair<UserId, TimePoint>>> findSession(
        Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const override;

    drogon::Task<> deleteSession(Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const override;
};

} // конец Coo
