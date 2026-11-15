#include "RequestFilter.hpp"

#include "common/presentation/error/HttpErrorResponse.hpp"

#include <boost/uuid/uuid_io.hpp>

#include <chrono>
#include <string_view>
#include <utility>

namespace Coo::Common {

static bool validRequestId(std::string_view id) noexcept
{
    boost::uuids::uuid uuid;
    const auto* end = id.data() + id.size();
    const auto parsed = boost::uuids::from_chars(id.data(), end, uuid);
    return parsed && parsed.ptr == end &&
           uuid.variant() == boost::uuids::uuid::variant_rfc_4122 &&
           uuid.version() == boost::uuids::uuid::version_random_number_based;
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
