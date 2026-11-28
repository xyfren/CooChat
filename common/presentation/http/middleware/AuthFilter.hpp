#pragma once

#include "common/AuthenticatedSession.hpp"

#include <drogon/HttpFilter.h>

#include <optional>
#include <string>

namespace Coo {

class IAccountsFacade;

} // конец Coo

namespace Coo::Common {

class AuthFilter final : public drogon::HttpCoroFilter<AuthFilter, false> {
public:
    AuthFilter(const IAccountsFacade& accounts, std::string webOrigin);

    drogon::Task<drogon::HttpResponsePtr> doFilter(const drogon::HttpRequestPtr& request) override;

    static const std::optional<AuthenticatedSession>&
    session(const drogon::HttpRequest& request);

private:
    const IAccountsFacade& accounts_;
    const std::string webOrigin_;
};

} // конец Coo::Common
