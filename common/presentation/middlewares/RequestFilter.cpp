#include "RequestFilter.hpp"

#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/utils/RequestId.hpp"

#include <boost/uuid/random_generator.hpp>

#include <chrono>
#include <utility>

namespace Coo::Common {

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
            limiter = drogon::RateLimiter::newRateLimiter(drogon::RateLimiterType::kTokenBucket, capacity, std::chrono::minutes(1));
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

    if (request->path() == "/ws" && !request->headers().contains("x-request-id")) {
        request->addHeader("X-Request-ID", boost::uuids::to_string(boost::uuids::random_generator{}()));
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

} // конец Coo::Common
