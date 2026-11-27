#include "AuthFilter.hpp"

#include "accounts/IAccountsFacade.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/utils/SessionToken.hpp"

#include <utility>

namespace Coo::Common {
namespace {

const std::string sessionKey = "coochat.authenticatedSession";

} // конец безымянного пространства имён

AuthFilter::AuthFilter(const IAccountsFacade& accounts, std::string webOrigin)
    : accounts_(accounts), webOrigin_(std::move(webOrigin))
{
}

const std::optional<AuthenticatedSession>& AuthFilter::session(const drogon::HttpRequest& request)
{
    return request.attributes()->get<std::optional<AuthenticatedSession>>(sessionKey);
}

drogon::Task<drogon::HttpResponsePtr> AuthFilter::doFilter(const drogon::HttpRequestPtr& request)
{
    if (request->method() == drogon::Options) {
        co_return nullptr;
    }

    const auto token = sessionToken(*request, webOrigin_);
    if (token.empty()) {
        co_return httpErrorResponse(*request, Error::InvalidSession);
    }

    const auto verified = co_await accounts_.verifySession(token);
    if (!verified) {
        co_return httpErrorResponse(*request, verified.error());
    }

    request->attributes()->insert(sessionKey, std::optional{*verified});
    co_return nullptr;
}

} // конец Coo::Common
