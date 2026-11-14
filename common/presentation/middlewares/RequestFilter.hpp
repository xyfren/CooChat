#pragma once

#include <drogon/CacheMap.h>
#include <drogon/HttpFilter.h>
#include <drogon/RateLimiter.h>

#include <cstddef>
#include <functional>
#include <map>
#include <string>

namespace Coo::Common {

class RequestFilter final : public drogon::HttpFilter<RequestFilter, false> {
public:
    using RouteLimits = std::map<std::string, std::size_t, std::less<>>;

    RequestFilter(trantor::EventLoop* loop, RouteLimits routeLimits);

    void doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                  drogon::FilterChainCallback&& next) override;

private:
    bool allow(const drogon::HttpRequest& request, std::size_t capacity);

    const RouteLimits routeLimits_;
    drogon::CacheMap<std::string, drogon::RateLimiterPtr> limits_;
};

} // namespace Coo::Common
