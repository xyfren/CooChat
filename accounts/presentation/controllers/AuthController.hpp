#pragma once

#include "accounts/application/dtos/AuthRequestDto.hpp"
#include "common/Error.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"
#include "common/presentation/middlewares/SessionAuthFilter.hpp"

#include <drogon/HttpController.h>
#include <trantor/utils/ConcurrentTaskQueue.h>

#include <expected>
#include <functional>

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
                   const LogoutUseCase& logout, trantor::ConcurrentTaskQueue& workers);

    METHOD_LIST_BEGIN
        const auto& requestFilter = Common::RequestFilter::classTypeName();
        const auto& sessionAuthFilter = Common::SessionAuthFilter::classTypeName();

        ADD_METHOD_TO(AuthController::registerUser, registerPath, drogon::Post, drogon::Options, requestFilter);
        ADD_METHOD_TO(AuthController::login, loginPath, drogon::Post, drogon::Options, requestFilter);
        ADD_METHOD_TO(AuthController::logout, "/api/v1/auth/logout", drogon::Post, drogon::Options,
                      requestFilter, sessionAuthFilter);
    METHOD_LIST_END

    using Respond = std::function<void(const drogon::HttpResponsePtr&)>;

    void registerUser(const drogon::HttpRequestPtr& request, Respond&& respond, RegisterRequest&& body);
    void login(const drogon::HttpRequestPtr& request, Respond&& respond, LoginRequest&& body);
    void logout(const drogon::HttpRequestPtr& request, Respond&& respond);

private:
    const RegisterUserUseCase& registerUser_;
    const LoginUseCase& login_;
    const LogoutUseCase& logout_;
    trantor::ConcurrentTaskQueue& workers_;
};

} // конец Coo
