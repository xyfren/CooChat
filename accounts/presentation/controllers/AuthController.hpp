#pragma once

#include "accounts/application/dtos/AuthRequestDto.hpp"
#include "common/Error.hpp"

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

    static void initPathRouting();

    using Respond = std::function<void(const drogon::HttpResponsePtr&)>;

    void registerUser(const drogon::HttpRequestPtr& request, Respond&& respond, RegisterRequest&& body);
    void login(const drogon::HttpRequestPtr& request, Respond&& respond, LoginRequest&& body);
    void logout(const drogon::HttpRequestPtr& request, Respond&& respond);

private:
    template<class UseCase, class Input>
    void runOnWorker(const drogon::HttpRequestPtr& request, Respond&& respond,
                     const UseCase& useCase, Input input);

    const RegisterUserUseCase& registerUser_;
    const LoginUseCase& login_;
    const LogoutUseCase& logout_;
    trantor::ConcurrentTaskQueue& workers_;
};

} // конец Coo
