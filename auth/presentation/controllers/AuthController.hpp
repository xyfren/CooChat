#pragma once

#include "auth/application/dtos/AuthRequestDto.hpp"
#include "common/Error.hpp"

#include <drogon/HttpController.h>
#include <trantor/utils/ConcurrentTaskQueue.h>

#include <expected>
#include <functional>
#include <memory>

namespace Coo {

class Auth;

using RegisterRequest = std::expected<RegisterRequestDto, Common::Error>;
using LoginRequest = std::expected<LoginRequestDto, Common::Error>;

} // namespace Coo

namespace drogon {

template<>
Coo::RegisterRequest fromRequest(const HttpRequest& request);

template<>
Coo::LoginRequest fromRequest(const HttpRequest& request);

} // namespace drogon

namespace Coo {

class AuthController final : public drogon::HttpController<AuthController, false> {
public:
    AuthController(std::shared_ptr<Auth> auth, trantor::ConcurrentTaskQueue& workers);

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthController::registerUser, "/api/v1/auth/register", drogon::Post, drogon::Options, "Coo::Common::RequestFilter");
    ADD_METHOD_TO(AuthController::login, "/api/v1/auth/login", drogon::Post, drogon::Options, "Coo::Common::RequestFilter");
    ADD_METHOD_TO(AuthController::logout, "/api/v1/auth/logout", drogon::Post, drogon::Options, "Coo::Common::RequestFilter", "Coo::Common::SessionAuthFilter");
    METHOD_LIST_END

    using Respond = std::function<void(const drogon::HttpResponsePtr&)>;

    void registerUser(const drogon::HttpRequestPtr& request, Respond&& respond, RegisterRequest&& body);
    void login(const drogon::HttpRequestPtr& request, Respond&& respond, LoginRequest&& body);
    void logout(const drogon::HttpRequestPtr& request, Respond&& respond);

private:
    template<class UseCase, class Input>
    void runOnWorker(const drogon::HttpRequestPtr& request, Respond&& respond,
                     const UseCase& useCase, Input input);

    std::shared_ptr<Auth> auth_;
    trantor::ConcurrentTaskQueue& workers_;
};

} // namespace Coo
