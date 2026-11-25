#pragma once

#include "common/UserId.hpp"

#include <drogon/HttpFilter.h>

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

class AuthFilter final : public drogon::HttpCoroFilter<AuthFilter, false> {
public:
    AuthFilter(const IAccountsFacade& accounts, std::string webOrigin);

    drogon::Task<drogon::HttpResponsePtr> doFilter(const drogon::HttpRequestPtr& request) override;

    static const std::optional<AuthenticatedSession>&
    session(const drogon::HttpRequest& request);

private:
    std::string_view sessionToken(const drogon::HttpRequest& request) const;

    const IAccountsFacade& accounts_;
    const std::string webOrigin_;
};

} // конец Coo::Common
