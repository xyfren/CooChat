#pragma once

#include "accounts/presentation/http/dto/AuthDtos.hpp"
#include "common/Error.hpp"
#include "common/presentation/http/middleware/AuthFilter.hpp"
#include "common/presentation/http/middleware/RequestFilter.hpp"

#include <drogon/HttpController.h>
#include <drogon/utils/coroutine.h>

#include <expected>

namespace Coo {

class LoginUseCase;
class LogoutUseCase;
class RegisterUserUseCase;

using RegisterRequest = std::expected<RegisterRequestDto, Common::Error>;
using LoginRequest = std::expected<LoginRequestDto, Common::Error>;

} // конец Coo

namespace drogon {

template<>
Coo::RegisterRequest fromRequest(const HttpRequest& request);

template<>
Coo::LoginRequest fromRequest(const HttpRequest& request);

} // конец drogon

namespace Coo {

class AuthController final : public drogon::HttpController<AuthController, false> {
public:
    static constexpr char registerPath[] = "/api/v1/auth/register";
    static constexpr char loginPath[] = "/api/v1/auth/login";

    AuthController(const RegisterUserUseCase& registerUser, const LoginUseCase& login,
                   const LogoutUseCase& logout);

    METHOD_LIST_BEGIN
        const auto& requestFilter = Common::RequestFilter::classTypeName();
        const auto& authFilter = Common::AuthFilter::classTypeName();

        ADD_METHOD_TO(AuthController::registerUser, registerPath, drogon::Post, drogon::Options, requestFilter);
        ADD_METHOD_TO(AuthController::login, loginPath, drogon::Post, drogon::Options, requestFilter);
        ADD_METHOD_TO(AuthController::logout, "/api/v1/auth/logout", drogon::Post, drogon::Options,
                      requestFilter, authFilter);
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> registerUser(drogon::HttpRequestPtr request, RegisterRequest body);
    drogon::Task<drogon::HttpResponsePtr> login(drogon::HttpRequestPtr request, LoginRequest body);
    drogon::Task<drogon::HttpResponsePtr> logout(drogon::HttpRequestPtr request);

private:
    const RegisterUserUseCase& registerUser_;
    const LoginUseCase& login_;
    const LogoutUseCase& logout_;
};

} // конец Coo
