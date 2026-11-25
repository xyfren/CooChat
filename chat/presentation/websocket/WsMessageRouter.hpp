#pragma once

#include "WsConnectionContext.hpp"
#include "WsMessage.hpp"
#include "WsResponse.hpp"

#include <drogon/utils/coroutine.h>

#include <any>
#include <expected>
#include <functional>
#include <map>
#include <optional>
#include <string_view>

namespace Coo {

class WsMessageRouter {
public:
    struct Route {
        WsMessage::Type type;
        std::function<std::expected<std::any, Common::Error>(std::string_view)> parse;
        std::function<drogon::Task<std::optional<WsResponse>>(
            const WsConnectionContext&, const std::optional<std::string>&, std::any)> handle;
    };

    using Routes = std::map<WsMessage::Action, Route>;

    explicit WsMessageRouter(Routes routes);

    drogon::Task<std::optional<WsResponse>> dispatch(const WsMessage& message,
                                                    const WsConnectionContext& context) const;

private:
    Routes routes_;
};

} // конец Coo
