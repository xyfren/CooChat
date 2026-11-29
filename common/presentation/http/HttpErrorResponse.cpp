#include "HttpErrorResponse.hpp"

#include "common/presentation/http/dto/HttpErrorResponseDto.hpp"
#include "common/presentation/http/HttpResponseBuilder.hpp"

namespace Coo::Common {

static drogon::HttpStatusCode statusForError(Error error)
{
    using enum Error;
    switch (error) {
        case AccountExists:
            return drogon::k409Conflict;
        case InvalidCredentials:
        case InvalidSession:
            return drogon::k401Unauthorized;
        case ResourceNotFound:
            return drogon::k404NotFound;
        case RequestTooLarge:
            return drogon::k413RequestEntityTooLarge;
        case RateLimited:
            return drogon::k429TooManyRequests;
        case AuthBusy:
        case AnalyzerUnavailable:
            return drogon::k503ServiceUnavailable;
        case InternalServerError:
            return drogon::k500InternalServerError;
        default:
            return drogon::k400BadRequest;
    }
}

drogon::HttpResponsePtr httpErrorResponse(const drogon::HttpRequest& request, Error error)
{
    const auto message = describeError(error, request.getHeader("Accept-Language"));
    auto response = jsonResponse(statusForError(error), HttpErrorResponseDto{{message.text, message.type}});
    if (error == Error::InvalidSession) {
        response->addHeader("WWW-Authenticate", "Bearer");
    }
    return response;
}

} // конец Coo::Common
