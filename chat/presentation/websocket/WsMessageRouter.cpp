#include "WsMessageRouter.hpp"

#include <utility>

namespace Coo {

WsMessageRouter::WsMessageRouter(Routes routes) : routes_(std::move(routes))
{
}

drogon::Task<std::optional<WsResponse>> WsMessageRouter::dispatch(const WsMessage& message,
                                                                const WsConnectionContext& context) const
{
    const auto fail = [&message, &context](Common::Error error) -> std::optional<WsResponse> {
        if (message.id) {
            return WsResponse::fail(*message.id, error, context.acceptLanguage);
        }
        return std::nullopt;
    };

    const auto entry = routes_.find(message.action);
    if (entry == routes_.end()) {
        co_return fail(Common::Error::UnknownRequestType);
    }

    const auto& route = entry->second;
    if (message.type != route.type) {
        co_return fail(Common::Error::MessageTypeNotAllowed);
    }

    auto payload = route.parse(message.payload.str);
    if (!payload) {
        co_return fail(payload.error());
    }

    auto response = co_await route.handle(context, message.id, std::move(*payload));
    if (message.type == WsMessage::Type::Event) {
        co_return std::nullopt;
    }
    co_return response;
}

} // конец Coo
