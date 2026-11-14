#include "AuthController.hpp"

#include "auth/Auth.hpp"
#include "auth/application/dtos/AuthResponseDto.hpp"
#include "common/presentation/dtos/Dto.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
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

} // namespace drogon

namespace Coo {

static drogon::HttpResponsePtr authSuccess(Session session)
{
    return Common::jsonResponse(drogon::k200OK, AuthSuccessResponseDto{SessionResponseDto{std::move(session.sessionToken)}});
}

static drogon::HttpResponsePtr authSuccess()
{
    return Common::httpResponse(drogon::k204NoContent);
}

AuthController::AuthController(std::shared_ptr<Auth> auth, trantor::ConcurrentTaskQueue& workers)
    : auth_(std::move(auth)), workers_(workers)
{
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
            LOG_ERROR << "Authentication operation failed";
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

    runOnWorker(request, std::move(respond), auth_->registerUser, std::move(*body));
}

void AuthController::login(const drogon::HttpRequestPtr& request, Respond&& respond, LoginRequest&& body)
{
    if (!body) {
        respond(Common::httpErrorResponse(*request, body.error()));
        return;
    }

    runOnWorker(request, std::move(respond), auth_->login, std::move(*body));
}

void AuthController::logout(const drogon::HttpRequestPtr& request, Respond&& respond)
{
    const auto& session = Common::SessionAuthFilter::session(*request);
    if (!session) {
        respond(Common::httpErrorResponse(*request, Common::Error::InvalidSession));
        return;
    }

    runOnWorker(request, std::move(respond), auth_->logout, session->token);
}

} // namespace Coo
