#include "RequestFilter.hpp"

#include "common/presentation/error/HttpErrorResponse.hpp"

#include <chrono>
#include <string_view>
#include <utility>

namespace Coo::Common {

static bool validRequestId(std::string_view id)
{
    if (id.size() != 36 || id[14] != '4' || std::string_view("89aAbB").find(id[19]) == std::string_view::npos) {
        return false;
    }
    for (std::size_t index = 0; index < id.size(); ++index) {
        const bool separator = index == 8 || index == 13 || index == 18 || index == 23;
        const auto validCharacters = separator ? std::string_view("-") : std::string_view("0123456789abcdefABCDEF");
        if (validCharacters.find(id[index]) == std::string_view::npos) {
            return false;
        }
    }
    return true;
}

RequestFilter::RequestFilter(trantor::EventLoop* loop, RouteLimits routeLimits)
    : routeLimits_(std::move(routeLimits)), limits_(loop)
{
}

bool RequestFilter::allow(const drogon::HttpRequest& request, std::size_t capacity)
{
    auto key = std::string(request.matchedPathPattern()) + ':' + request.peerAddr().toIp();
    bool allowed = false;
    limits_.modify(key, [&](drogon::RateLimiterPtr& limiter) {
        if (!limiter) {
            limiter = drogon::RateLimiter::newRateLimiter(drogon::RateLimiterType::kTokenBucket,
                                                         capacity, std::chrono::minutes(1));
        }
        allowed = limiter->isAllowed();
    }, 120);
    return allowed;
}

void RequestFilter::doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                             drogon::FilterChainCallback&& next)
{
    if (request->method() == drogon::Options) {
        next();
        return;
    }

    if (!validRequestId(request->getHeader("X-Request-ID"))) {
        reject(httpErrorResponse(*request, Error::InvalidRequestId));
        return;
    }
    if (request->body().size() > 8192) {
        reject(httpErrorResponse(*request, Error::RequestTooLarge));
        return;
    }

    const auto limit = routeLimits_.find(request->matchedPathPattern());
    if (limit != routeLimits_.end() && !allow(*request, limit->second)) {
        reject(httpErrorResponse(*request, Error::RateLimited));
        return;
    }
    next();
}

} // namespace Coo::Common
