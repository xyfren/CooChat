#include "AuthController.hpp"

#include "accounts/application/dtos/AuthResponseDto.hpp"
#include "accounts/application/usecases/LoginUseCase.hpp"
#include "accounts/application/usecases/LogoutUseCase.hpp"
#include "accounts/application/usecases/RegisterUserUseCase.hpp"
#include "common/presentation/dtos/Dto.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/utils/HttpResponseBuilder.hpp"

#include <drogon/Cookie.h>

#include <string>
#include <utility>

namespace drogon {

template<>
Coo::RegisterRequest fromRequest(const HttpRequest& request)
{
    return Coo::parseDto<Coo::RegisterRequestDto>(request.body());
}

template<>
Coo::LoginRequest fromRequest(const HttpRequest& request)
{
    return Coo::parseDto<Coo::LoginRequestDto>(request.body());
}

} // конец drogon

namespace Coo {

static drogon::Cookie makeSessionCookie(std::string token)
{
    drogon::Cookie cookie("coochat_session", std::move(token));
    cookie.setPath("/");
    cookie.setHttpOnly(true);
    cookie.setSecure(true);
    cookie.setSameSite(drogon::Cookie::SameSite::kLax);
    cookie.setMaxAge(31 * 24 * 60 * 60);
    return cookie;
}

static drogon::HttpResponsePtr sessionResponse(Session session)
{
    auto cookie = makeSessionCookie(session.sessionToken);
    auto response = Common::jsonResponse(drogon::k200OK,
        AuthSuccessResponseDto{SessionResponseDto{std::move(session.sessionToken)}});
    response->addCookie(std::move(cookie));
    return response;
}

static drogon::HttpResponsePtr logoutResponse()
{
    auto response = Common::httpResponse(drogon::k204NoContent);
    auto cookie = makeSessionCookie({});
    cookie.setMaxAge(0);
    response->addCookie(std::move(cookie));
    return response;
}

AuthController::AuthController(const RegisterUserUseCase& registerUser, const LoginUseCase& login,
                               const LogoutUseCase& logout)
    : registerUser_(registerUser), login_(login), logout_(logout)
{
}

drogon::Task<drogon::HttpResponsePtr> AuthController::registerUser(drogon::HttpRequestPtr request,
                                                                 RegisterRequest body)
{
    if (!body) {
        co_return Common::httpErrorResponse(*request, body.error());
    }

    auto session = co_await registerUser_(*body);
    if (!session) {
        co_return Common::httpErrorResponse(*request, session.error());
    }

    co_return sessionResponse(std::move(*session));
}

drogon::Task<drogon::HttpResponsePtr> AuthController::login(drogon::HttpRequestPtr request, LoginRequest body)
{
    if (!body) {
        co_return Common::httpErrorResponse(*request, body.error());
    }

    auto session = co_await login_(*body);
    if (!session) {
        co_return Common::httpErrorResponse(*request, session.error());
    }

    co_return sessionResponse(std::move(*session));
}

drogon::Task<drogon::HttpResponsePtr> AuthController::logout(drogon::HttpRequestPtr request)
{
    const auto& session = Common::AuthFilter::session(*request);
    if (!session) {
        co_return Common::httpErrorResponse(*request, Common::Error::InvalidSession);
    }

    co_await logout_(*session);
    co_return logoutResponse();
}

} // конец Coo
