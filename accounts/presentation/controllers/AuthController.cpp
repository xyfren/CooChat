#include "AuthController.hpp"

#include "accounts/application/dtos/AuthResponseDto.hpp"
#include "accounts/application/usecases/LoginUseCase.hpp"
#include "accounts/application/usecases/LogoutUseCase.hpp"
#include "accounts/application/usecases/RegisterUserUseCase.hpp"
#include "common/presentation/dtos/Dto.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/middlewares/AuthFilter.hpp"
#include "common/presentation/utils/HttpResponseBuilder.hpp"
#include "common/presentation/utils/RunUseCase.hpp"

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

static constexpr Common::UseCaseQueueOptions authQueueOptions{64, Common::Error::AuthBusy};

static drogon::Cookie makeWsSessionCookie(std::string token)
{
    drogon::Cookie cookie("coochat_ws_session", std::move(token));
    cookie.setPath("/ws");
    cookie.setHttpOnly(true);
    cookie.setSecure(true);
    cookie.setSameSite(drogon::Cookie::SameSite::kLax);
    return cookie;
}

static drogon::HttpResponsePtr sessionResponse(Session session)
{
    auto cookie = makeWsSessionCookie(session.sessionToken);
    auto response = Common::jsonResponse(drogon::k200OK,
        AuthSuccessResponseDto{SessionResponseDto{std::move(session.sessionToken)}});
    response->addCookie(std::move(cookie));
    return response;
}

static drogon::HttpResponsePtr logoutResponse()
{
    auto response = Common::httpResponse(drogon::k204NoContent);
    auto cookie = makeWsSessionCookie({});
    cookie.setMaxAge(0);
    response->addCookie(std::move(cookie));
    return response;
}

AuthController::AuthController(const RegisterUserUseCase& registerUser, const LoginUseCase& login,
                               const LogoutUseCase& logout, trantor::ConcurrentTaskQueue& workers)
    : registerUser_(registerUser), login_(login), logout_(logout), workers_(workers)
{
}

void AuthController::registerUser(const drogon::HttpRequestPtr& request, Respond&& respond,
                                  RegisterRequest&& body)
{
    if (!body) {
        respond(Common::httpErrorResponse(*request, body.error()));
        return;
    }

    Common::runUseCase(workers_, authQueueOptions, request, std::move(respond),
                       registerUser_, std::move(*body), sessionResponse);
}

void AuthController::login(const drogon::HttpRequestPtr& request, Respond&& respond, LoginRequest&& body)
{
    if (!body) {
        respond(Common::httpErrorResponse(*request, body.error()));
        return;
    }

    Common::runUseCase(workers_, authQueueOptions, request, std::move(respond),
                       login_, std::move(*body), sessionResponse);
}

void AuthController::logout(const drogon::HttpRequestPtr& request, Respond&& respond)
{
    const auto& session = Common::AuthFilter::session(*request);
    if (!session) {
        respond(Common::httpErrorResponse(*request, Common::Error::InvalidSession));
        return;
    }

    Common::runUseCase(workers_, authQueueOptions, request, std::move(respond),
                       logout_, session->token, logoutResponse);
}

} // конец Coo
