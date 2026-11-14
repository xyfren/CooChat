#pragma once

#include "common/Error.hpp"
#include "users/domain/models/UserId.hpp"

#include <drogon/HttpFilter.h>
#include <trantor/utils/ConcurrentTaskQueue.h>

#include <expected>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace Coo::Common {

struct AuthenticatedSession {
    UserId userId;
    std::string token;
};

class SessionAuthFilter final : public drogon::HttpFilter<SessionAuthFilter, false> {
public:
    using VerifySession = std::function<std::expected<UserId, Error>(std::string_view)>;

    SessionAuthFilter(trantor::ConcurrentTaskQueue& workers, VerifySession verifySession);

    void doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                  drogon::FilterChainCallback&& next) override;

    [[nodiscard]] static const std::optional<AuthenticatedSession>&
    session(const drogon::HttpRequest& request);

private:
    trantor::ConcurrentTaskQueue& workers_;
    const VerifySession verifySession_;
};

} // namespace Coo::Common
