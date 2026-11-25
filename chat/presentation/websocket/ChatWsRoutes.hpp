#pragma once

#include "WsMessageRouter.hpp"
#include "common/presentation/dtos/Dto.hpp"
#include "handlers/SendMessageHandler.hpp"

#include <utility>

namespace Coo {

template<class PayloadDto, class Handler>
WsMessageRouter::Route makeRequestRoute(
    std::expected<PayloadDto, Common::Error> (*parsePayload)(std::string_view), Handler handler)
{
    return {
        .type = WsMessage::Type::Request,
        .parse = [parsePayload](std::string_view json) -> std::expected<std::any, Common::Error> {
            auto payload = parsePayload(json);
            if (!payload) {
                return std::unexpected(payload.error());
            }
            return std::any(std::in_place_type<PayloadDto>, std::move(*payload));
        },
        .handle = [handler = std::move(handler)](const WsConnectionContext& context, 
            const std::optional<std::string>& requestId, std::any payload) -> drogon::Task<std::optional<WsResponse>> {
            co_return co_await handler(context, *requestId, std::any_cast<PayloadDto>(std::move(payload)));
        },
    };
}

inline WsMessageRouter makeChatWsRouter()
{
    return WsMessageRouter(WsMessageRouter::Routes{
        {WsMessage::Action::SendMessage,
         makeRequestRoute(parseDto<SendMessageRequestDto, true>, handleSendMessage)},
    });
}

} // конец Coo
