#include "AuthFilter.hpp"

#include "accounts/IAccountsFacade.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"

#include <algorithm>
#include <string_view>
#include <utility>

namespace Coo::Common {
namespace {

const std::string sessionKey = "coochat.authenticatedSession";

std::string_view bearerToken(const drogon::HttpRequest& request)
{
    std::string_view header = request.getHeader("Authorization");
    constexpr std::string_view scheme = "bearer";
    if (header.size() <= scheme.size() || header[scheme.size()] != ' ' ||
        !std::ranges::equal(header.substr(0, scheme.size()), scheme, [](char value, char lower) {
            return value == lower || value == lower - ('a' - 'A');
        })) {
        return {};
    }

    header.remove_prefix(scheme.size());
    const auto start = header.find_first_not_of(' ');
    if (start == std::string_view::npos) {
        return {};
    }
    return header.substr(start);
}

} // конец безымянного пространства имён

AuthFilter::AuthFilter(const IAccountsFacade& accounts, std::string webOrigin)
    : accounts_(accounts), webOrigin_(std::move(webOrigin))
{
}

std::string_view AuthFilter::sessionToken(const drogon::HttpRequest& request) const
{
    if (request.headers().contains("authorization")) {
        return bearerToken(request);
    }

    const auto& origin = request.getHeader("Origin");
    if (request.path() == "/ws" && !origin.empty() && origin != "null" && origin == webOrigin_) {
        return request.getCookie("coochat_ws_session");
    }
    return {};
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

    const auto token = sessionToken(*request);
    if (token.empty()) {
        co_return httpErrorResponse(*request, Error::InvalidSession);
    }

    const auto userId = co_await accounts_.verifySession(token);
    if (!userId) {
        co_return httpErrorResponse(*request, userId.error());
    }

    request->attributes()->insert(sessionKey, std::optional{AuthenticatedSession{*userId, std::string(token)}});
    co_return nullptr;
}

} // конец Coo::Common
