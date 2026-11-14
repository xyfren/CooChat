#pragma once

#include "auth/domain/repositories/ICredentialsRepository.hpp"
#include "auth/database/dao/CredentialsDao.hpp"
#include "common/database/transaction/PqTransaction.hpp"

namespace Coo {

class CredentialsRepository final : public ICredentialsRepository {
public:
    void insertCredentials(
        Common::ITransaction& transaction, UserId userId, std::string_view passwordHash) const override
    {
        auto& native = dynamic_cast<PqTransaction&>(transaction).native();
        dao_.insertCredentials(native, userId, passwordHash);
    }

    [[nodiscard]] std::optional<Credentials> findByUsername(
        Common::ITransaction& transaction, std::string_view username) const override
    {
        auto& native = dynamic_cast<PqTransaction&>(transaction).native();
        return dao_.findByUsername(native, username);
    }

private:
    CredentialsDao dao_;
};

} // namespace Coo
