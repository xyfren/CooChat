#pragma once

#include "common/UserId.hpp"

#include <drogon/HttpFilter.h>
#include <trantor/utils/ConcurrentTaskQueue.h>

#include <optional>
#include <string>

namespace Coo {

class IAccountsFacade;

} // конец Coo

namespace Coo::Common {

struct AuthenticatedSession {
    UserId userId;
    std::string token;
};

class SessionAuthFilter final : public drogon::HttpFilter<SessionAuthFilter, false> {
public:
    SessionAuthFilter(trantor::ConcurrentTaskQueue& workers, const IAccountsFacade& accounts);

    void doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                  drogon::FilterChainCallback&& next) override;

    [[nodiscard]] static const std::optional<AuthenticatedSession>&
    session(const drogon::HttpRequest& request);

private:
    trantor::ConcurrentTaskQueue& workers_;
    const IAccountsFacade& accounts_;
};

} // конец Coo::Common
