#include "AuthController.hpp"

#include "accounts/application/dtos/AuthResponseDto.hpp"
#include "accounts/application/usecases/LoginUseCase.hpp"
#include "accounts/application/usecases/LogoutUseCase.hpp"
#include "accounts/application/usecases/RegisterUserUseCase.hpp"
#include "common/presentation/dtos/Dto.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"
#include "common/presentation/middlewares/SessionAuthFilter.hpp"
#include "common/presentation/utils/HttpResponseBuilder.hpp"

#include <exception>
#include <type_traits>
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

static drogon::HttpResponsePtr authSuccess(Session session)
{
    return Common::jsonResponse(drogon::k200OK, AuthSuccessResponseDto{SessionResponseDto{std::move(session.sessionToken)}});
}

static drogon::HttpResponsePtr authSuccess()
{
    return Common::httpResponse(drogon::k204NoContent);
}

AuthController::AuthController(const RegisterUserUseCase& registerUser, const LoginUseCase& login,
                               const LogoutUseCase& logout, trantor::ConcurrentTaskQueue& workers)
    : registerUser_(registerUser), login_(login), logout_(logout), workers_(workers)
{
}

void AuthController::initPathRouting()
{
    const auto& requestFilter = Common::RequestFilter::classTypeName();
    const auto& sessionAuthFilter = Common::SessionAuthFilter::classTypeName();

    ADD_METHOD_TO(AuthController::registerUser, registerPath, drogon::Post, drogon::Options, requestFilter);
    ADD_METHOD_TO(AuthController::login, loginPath, drogon::Post, drogon::Options, requestFilter);
    ADD_METHOD_TO(AuthController::logout, "/api/v1/auth/logout", drogon::Post, drogon::Options,
                  requestFilter, sessionAuthFilter);
}

template<class UseCase, class Input>
void AuthController::runOnWorker(const drogon::HttpRequestPtr& request, Respond&& respond,
                                 const UseCase& useCase, Input input)
{
    if (workers_.getTaskCount() >= 64) {
        respond(Common::httpErrorResponse(*request, Common::Error::AuthBusy));
        return;
    }

    workers_.runTaskInQueue([request, respond = std::move(respond), &useCase, input = std::move(input)] {
        drogon::HttpResponsePtr response;
        try {
            auto result = useCase(input);
            if (!result) {
                response = Common::httpErrorResponse(*request, result.error());
            } else if constexpr (std::is_void_v<typename decltype(result)::value_type>) {
                response = authSuccess();
            } else {
                response = authSuccess(std::move(*result));
            }
        } catch (const std::exception&) {
            LOG_ERROR << "Не получилось обработать запрос аутентификации";
            response = Common::httpErrorResponse(*request, Common::Error::InternalServerError);
        }
        respond(response);
    });
}

void AuthController::registerUser(const drogon::HttpRequestPtr& request, Respond&& respond,
                                  RegisterRequest&& body)
{
    if (!body) {
        respond(Common::httpErrorResponse(*request, body.error()));
        return;
    }

    runOnWorker(request, std::move(respond), registerUser_, std::move(*body));
}

void AuthController::login(const drogon::HttpRequestPtr& request, Respond&& respond, LoginRequest&& body)
{
    if (!body) {
        respond(Common::httpErrorResponse(*request, body.error()));
        return;
    }

    runOnWorker(request, std::move(respond), login_, std::move(*body));
}

void AuthController::logout(const drogon::HttpRequestPtr& request, Respond&& respond)
{
    const auto& session = Common::SessionAuthFilter::session(*request);
    if (!session) {
        respond(Common::httpErrorResponse(*request, Common::Error::InvalidSession));
        return;
    }

    runOnWorker(request, std::move(respond), logout_, session->token);
}

} // конец Coo
