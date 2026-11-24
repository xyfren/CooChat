#pragma once

#include "WsMessage.hpp"
#include "common/Error.hpp"
#include "common/UserId.hpp"

#include <glaze/core/common.hpp>

#include <any>
#include <expected>
#include <functional>
#include <map>
#include <string_view>

namespace Coo {

class WsMessageRouter {
public:
    using Result = std::expected<glz::raw_json, Common::Error>;
    using Reply = std::function<void(Result)>;

    struct Route {
        WsMessage::Type type;
        std::function<std::expected<std::any, Common::Error>(std::string_view)> parse;
        std::function<void(UserId, std::any&&, Reply)> handle;
    };

    using Routes = std::map<WsMessage::Action, Route>;

    explicit WsMessageRouter(Routes routes);

    void dispatch(const WsMessage& message, UserId userId, Reply reply) const;

private:
    Routes routes_;
};

} // конец Coo
