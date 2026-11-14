#pragma once

#include "auth/domain/repositories/ISessionRepository.hpp"
#include "auth/database/dao/SessionsDao.hpp"
#include "common/database/transaction/PqTransaction.hpp"

namespace Coo {

class SessionRepository final : public ISessionRepository {
public:
    void insertSession(
        Common::ITransaction& transaction, UserId userId, std::span<const unsigned char> tokenHash) const override
    {
        auto& native = dynamic_cast<PqTransaction&>(transaction).native();
        dao_.insertSession(native, userId, pqxx::binary_cast(tokenHash));
    }

    [[nodiscard]] std::optional<UserId> findSession(
        Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const override
    {
        auto& native = dynamic_cast<PqTransaction&>(transaction).native();
        return dao_.findSession(native, pqxx::binary_cast(tokenHash));
    }

    void deleteSession(
        Common::ITransaction& transaction, std::span<const unsigned char> tokenHash) const override
    {
        auto& native = dynamic_cast<PqTransaction&>(transaction).native();
        dao_.deleteSession(native, pqxx::binary_cast(tokenHash));
    }

private:
    SessionsDao dao_;
};

} // namespace Coo
