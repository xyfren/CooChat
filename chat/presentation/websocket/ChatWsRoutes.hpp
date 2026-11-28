#pragma once

#include "WsMessageRouter.hpp"
#include "common/presentation/ParseDto.hpp"
#include "handlers/SendMessageHandler.hpp"

#include <utility>

namespace Coo {

template<class PayloadDto, class Handler, class UseCase>
WsMessageRouter::Route makeRequestRoute(
    std::expected<PayloadDto, Common::Error> (*parsePayload)(std::string_view),
    Handler handler, const UseCase& useCase)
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
        .handle = [handler = std::move(handler), &useCase](const WsConnectionContext& context,
            const std::optional<std::string>& requestId, std::any payload) -> drogon::Task<std::optional<WsResponse>> {
            co_return co_await handler(useCase, context, *requestId, std::any_cast<PayloadDto>(std::move(payload)));
        },
    };
}

inline WsMessageRouter makeChatWsRouter(const SendMessageUseCase& sendMessage)
{
    return WsMessageRouter(WsMessageRouter::Routes{
        {WsMessage::Action::SendMessage,
         makeRequestRoute(parseDto<SendMessageRequestDto, true>, handleSendMessage, sendMessage)},
    });
}

} // конец Coo
