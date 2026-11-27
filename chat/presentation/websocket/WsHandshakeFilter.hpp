#pragma once

#include "WsHub.hpp"

#include <drogon/HttpFilter.h>

#include <string>

namespace Coo {

class WsHandshakeFilter final : public drogon::HttpFilter<WsHandshakeFilter, false> {
public:
    WsHandshakeFilter(WsHub& hub, std::string webOrigin);

    void doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                  drogon::FilterChainCallback&& accept) override;

    static ConnectionId registrationId(const drogon::HttpRequest& request);

private:
    WsHub& hub_;
    const std::string webOrigin_;
};

} // конец Coo
