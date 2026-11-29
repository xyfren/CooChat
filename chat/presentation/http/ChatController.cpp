#include "ChatController.hpp"

#include "chat/application/usecases/GetUserChatsUseCase.hpp"
#include "chat/application/usecases/GetChatMessagesUseCase.hpp"
#include "chat/presentation/http/dto/ChatListResponseDto.hpp"
#include "chat/presentation/http/dto/ChatMessagesResponseDto.hpp"
#include "common/presentation/http/HttpErrorResponse.hpp"
#include "common/presentation/utils/FormatTime.hpp"
#include "common/presentation/http/HttpResponseBuilder.hpp"

#include <charconv>
#include <optional>
#include <string_view>
#include <utility>

namespace Coo {

template<class T>
static std::optional<T> parseInteger(std::string_view text)
{
    T value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

drogon::Task<drogon::HttpResponsePtr> ChatController::getUserChats(drogon::HttpRequestPtr request)
{
    const auto limitText = request->getOptionalParameter<std::string>("limit");
    const auto offsetText = request->getOptionalParameter<std::string>("offset");
    const auto limit = parseInteger<std::uint32_t>(limitText.value_or("20"));
    const auto offset = parseInteger<std::int64_t>(offsetText.value_or("0"));
    if (!limit || *limit > 100 || !offset || *offset < 0) {
        co_return Common::httpErrorResponse(*request, Common::Error::InvalidParam);
    }

    auto chats = co_await getUserChats_(Common::AuthFilter::session(*request)->userId, *limit, *offset);
    ChatListResponseDto dto;
    dto.success.chats.reserve(chats.size());
    for (auto& chat : chats) {
        dto.success.chats.push_back({
            .id = std::to_string(chat.id),
            .name = std::move(chat.name),
            .avatarUrl = std::move(chat.avatarUrl),
            .type = chat.type == Chat::Type::Direct ? "direct" : "group",
        });
    }
    co_return Common::jsonResponse(drogon::k200OK, dto);
}

static std::optional<std::string> formatOptionalId(std::optional<MessageId> id)
{
    return id ? std::optional{std::to_string(*id)} : std::nullopt;
}

drogon::Task<drogon::HttpResponsePtr> ChatController::getChatMessages(
    drogon::HttpRequestPtr request, std::string chatIdText)
{
    const auto chatId = parseInteger<ChatId>(chatIdText);
    const auto& parameters = request->parameters();
    const auto limit = parameters.contains("limit")
        ? request->getOptionalParameter<std::int64_t>("limit") : 50;
    const auto before = request->getOptionalParameter<MessageId>("before");
    const auto after = request->getOptionalParameter<MessageId>("after");
    const auto sensitiveDataText = request->getOptionalParameter<std::string>("hasSensitiveData");
    if (!chatId || *chatId <= 0 || !limit || *limit < 1 || *limit > 100 ||
        (parameters.contains("before") && (!before || *before <= 0)) ||
        (parameters.contains("after") && (!after || *after <= 0)) || (before && after) ||
        (sensitiveDataText && *sensitiveDataText != "true" && *sensitiveDataText != "false")) {
        co_return Common::httpErrorResponse(*request, Common::Error::InvalidParam);
    }

    const auto userId = Common::AuthFilter::session(*request)->userId;
    const bool onlySensitiveData = sensitiveDataText && *sensitiveDataText == "true";
    auto messages = co_await getChatMessages_(userId, *chatId, *limit, before, after, onlySensitiveData);
    if (!messages) {
        co_return Common::httpErrorResponse(*request, messages.error());
    }
    ChatMessagesResponseDto dto;
    dto.success.messages.reserve(messages->size());
    for (auto& message : *messages) {
        dto.success.messages.push_back({
            .id = std::to_string(message.id),
            .senderId = std::to_string(message.senderId),
            .body = std::move(message.body),
            .hasSensitiveData = message.senderId == userId ? std::optional{message.hasSensitiveData} : std::nullopt,
            .createdAt = Common::formatApiTime(message.createdAt),
            .updatedAt = Common::formatApiTime(message.editedAt.value_or(message.createdAt)),
            .replyToMessageId = formatOptionalId(message.replyToMessageId),
            .forwardedFromMessageId = formatOptionalId(message.forwardedFromMessageId),
            .forwardedFromUserId = formatOptionalId(message.forwardedFromSenderId),
        });
    }
    co_return Common::jsonResponse(drogon::k200OK, dto);
}

} // конец Coo
