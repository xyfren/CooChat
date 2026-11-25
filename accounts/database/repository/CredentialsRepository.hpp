#pragma once

#include "accounts/application/ports/repositories/ICredentialsRepository.hpp"

namespace Coo {

class CredentialsRepository final : public ICredentialsRepository {
public:
    drogon::Task<> insertCredentials(Common::ITransaction& transaction, UserId userId, std::string_view passwordHash) const override;

    drogon::Task<std::optional<Credentials>> findByUsername(Common::ITransaction& transaction, std::string_view username) const override;
};

} // конец Coo
