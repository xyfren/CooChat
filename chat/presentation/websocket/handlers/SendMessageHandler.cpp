#include "SendMessageHandler.hpp"

#include "common/presentation/utils/FormatTime.hpp"

#include <glaze/glaze.hpp>
#include <trantor/utils/Logger.h>

#include <utility>

namespace Coo {

drogon::Task<WsResponse> handleSendMessage(const SendMessageUseCase& sendMessage,
                                          const WsConnectionContext& context, std::string_view requestId,
                                          SendMessageRequestDto payload)
{
    auto& message = payload.message;
    SendMessageInput input{
        .idempotencyKey = payload.idempotencyKey,
        .chatId = message.chatId,
        .recipientId = message.recipientId,
        .type = std::move(message.type),
        .hasSensitiveData = message.hasSensitiveData,
    };
    if (message.content) {
        input.body = std::move(message.content->body);
    }
    if (message.replyTo) {
        input.replyToMessageId = message.replyTo->messageId;
    }
    if (message.forwardedFrom) {
        input.forwardedFromMessageId = message.forwardedFrom->messageId;
    }

    const auto result = co_await sendMessage(context.userId, input, context.connectionId);
    if (!result) {
        co_return WsResponse::fail(requestId, result.error(), context.acceptLanguage);
    }

    auto json = glz::write_json(SendMessageSuccessDto{
        .message = {result->messageId, Common::formatApiTime(result->createdAt), result->hasSensitiveData},
        .chat = {result->chatId, result->chatType == Chat::Type::Direct ? "direct" : "group"},
    });
    if (!json) {
        LOG_ERROR << "Не получилось сериализовать результат SEND_MESSAGE " << std::string(requestId);
        co_return WsResponse::fail(requestId, Common::Error::InternalServerError, context.acceptLanguage);
    }
    co_return WsResponse{
        .id = std::string(requestId),
        .success = glz::raw_json{std::move(*json)},
    };
}

} // конец Coo
