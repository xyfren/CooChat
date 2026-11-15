#pragma once

#include "accounts/domain/repositories/ICredentialsRepository.hpp"

namespace Coo {

class CredentialsRepository final : public ICredentialsRepository {
public:
    void insertCredentials(
        Common::ITransaction& transaction, UserId userId, std::string_view passwordHash) const override;

    [[nodiscard]] std::optional<Credentials> findByUsername(
        Common::ITransaction& transaction, std::string_view username) const override;
};

} // конец Coo
