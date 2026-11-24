#pragma once

#include "common/UserId.hpp"

#include <drogon/HttpFilter.h>
#include <trantor/utils/ConcurrentTaskQueue.h>

#include <optional>
#include <string>
#include <string_view>

namespace Coo {

class IAccountsFacade;

} // конец Coo

namespace Coo::Common {

struct AuthenticatedSession {
    UserId userId;
    std::string token;
};

class AuthFilter final : public drogon::HttpFilter<AuthFilter, false> {
public:
    AuthFilter(trantor::ConcurrentTaskQueue& workers, const IAccountsFacade& accounts, std::string webOrigin);

    void doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                  drogon::FilterChainCallback&& next) override;

    static const std::optional<AuthenticatedSession>&
    session(const drogon::HttpRequest& request);

private:
    std::string_view sessionToken(const drogon::HttpRequest& request) const;

    trantor::ConcurrentTaskQueue& workers_;
    const IAccountsFacade& accounts_;
    const std::string webOrigin_;
};

} // конец Coo::Common
