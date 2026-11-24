#include "AuthFilter.hpp"

#include "accounts/IAccountsFacade.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"

#include <trantor/utils/Logger.h>

#include <algorithm>
#include <exception>
#include <expected>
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

AuthFilter::AuthFilter(trantor::ConcurrentTaskQueue& workers, const IAccountsFacade& accounts, std::string webOrigin)
    : workers_(workers), accounts_(accounts), webOrigin_(std::move(webOrigin))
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

void AuthFilter::doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                          drogon::FilterChainCallback&& next)
{
    if (request->method() == drogon::Options) {
        next();
        return;
    }

    const auto token = sessionToken(*request);
    if (token.empty()) {
        reject(httpErrorResponse(*request, Error::InvalidSession));
        return;
    }
    if (workers_.getTaskCount() >= 64) {
        reject(httpErrorResponse(*request, Error::AuthBusy));
        return;
    }

    workers_.runTaskInQueue([this, request, token = std::string(token),
                             reject = std::move(reject), next = std::move(next)]() mutable {
        std::expected<UserId, Error> result;
        try {
            result = accounts_.verifySession(token);
            if (result) {
                request->attributes()->insert(
                    sessionKey, std::optional{AuthenticatedSession{*result, std::move(token)}});
            }
        } catch (const std::exception&) {
            LOG_ERROR << "Не получилось проверить сессию";
            result = std::unexpected(Error::InternalServerError);
        }

        if (!result) {
            reject(httpErrorResponse(*request, result.error()));
            return;
        }
        next();
    });
}

} // конец Coo::Common
