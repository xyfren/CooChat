#pragma once

#include "auth/application/AuthService.hpp"
#include "auth/application/usecases/LoginUseCase.hpp"
#include "auth/application/usecases/LogoutUseCase.hpp"
#include "auth/application/usecases/RegisterUserUseCase.hpp"

namespace Coo {

class Auth {
private:
    const AuthService service_;

public:
    Auth(Common::ITransactionManager& transactions, const Users& users,
         const ICredentialsRepository& credentials, const ISessionRepository& sessions)
        : service_(transactions, users, sessions), registerUser(transactions, users, credentials, service_),
          login(transactions, users, credentials, service_),
          logout(transactions, sessions, service_)
    {
    }

    Auth(const Auth&) = delete;
    Auth& operator=(const Auth&) = delete;

    [[nodiscard]] std::expected<UserId, Common::Error> verifySession(std::string_view token) const
    {
        return service_.verifySession(token);
    }

    const RegisterUserUseCase registerUser;
    const LoginUseCase login;
    const LogoutUseCase logout;
};

} // namespace Coo
