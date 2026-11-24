#include "WsMessageRouter.hpp"

#include <utility>

namespace Coo {

WsMessageRouter::WsMessageRouter(Routes routes) : routes_(std::move(routes))
{
}

void WsMessageRouter::dispatch(const WsMessage& message, UserId userId, Reply reply) const
{
    const auto entry = routes_.find(message.action);
    if (entry == routes_.end()) {
        reply(std::unexpected(Common::Error::UnknownRequestType));
        return;
    }

    const auto& route = entry->second;
    if (message.type != route.type) {
        reply(std::unexpected(Common::Error::MessageTypeNotAllowed));
        return;
    }

    auto payload = route.parse(message.payload.str);
    if (!payload) {
        reply(std::unexpected(payload.error()));
        return;
    }

    route.handle(userId, std::move(*payload), std::move(reply));
}

} // конец Coo
