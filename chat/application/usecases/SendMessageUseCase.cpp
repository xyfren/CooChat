#include "SendMessageUseCase.hpp"

#include "common/Consts.hpp"

#include <optional>
#include <string>
#include <utility>

namespace Coo {

using Common::Error;

std::optional<Error> SendMessageUseCase::validateInput(UserId senderId, const SendMessageInput& input)
{
    // ровно один адресат
    if (input.chatId.has_value() == input.recipientId.has_value()) {
        return Error::MissingRequiredFields;
    }

    // положительные ID сущностей
    if (senderId <= 0 || (input.chatId && *input.chatId <= 0) ||
        (input.recipientId && *input.recipientId <= 0) ||
        (input.replyToMessageId && *input.replyToMessageId <= 0) ||
        (input.forwardedFromMessageId && *input.forwardedFromMessageId <= 0)) {
        return Error::InvalidFieldValue;
    }

    // при пересылке — только ссылка на источник
    if (input.forwardedFromMessageId) {
        if (input.type || input.body || input.replyToMessageId) {
            return Error::InvalidFieldValue;
        }
        return std::nullopt;
    }

    // обязательные поля обычного сообщения
    if (!input.type || !input.body) {
        return Error::MissingRequiredFields;
    }

    // поддерживаются только текстовые сообщения
    if (*input.type != "text") {
        return Error::MessageTypeNotAllowed;
    }

    const auto& body = *input.body;
    // ограничение размера текста в байтах
    if (body.size() > Common::Consts::maxTextMessageSizeBytes) {
        return Error::TextMessageSizeLimitExceeded;
    }

    // проверка пустого текста и нулевого байта
    if (body.find_first_not_of(" \t\r\n") == std::string::npos || body.find('\0') != std::string::npos) {
        return Error::InvalidFieldValue;
    }
    return std::nullopt;
}

SendMessageUseCase::SendMessageUseCase(Common::ITransactionManager& transactions, const IChatRepository& chats,
                                       const IMessageRepository& messages, const IAccountsFacade& accounts,
                                       IRealtimeGateway& realtimeGateway)
    : transactions_(transactions), chats_(chats), messages_(messages), accounts_(accounts),
      realtimeGateway_(realtimeGateway)
{
}

drogon::Task<std::expected<Chat, Error>> SendMessageUseCase::resolveChat(Common::ITransaction& transaction, UserId senderId, const SendMessageInput& input) const
{
    if (input.chatId) {
        if (auto chat = co_await chats_.findForMember(transaction, *input.chatId, senderId)) {
            co_return *chat;
        }
        co_return std::unexpected(Error::ResourceNotFound);
    }

    const auto recipientId = *input.recipientId;
    if (senderId == recipientId || !(co_await accounts_.isUserActive(transaction, senderId)) ||
        !(co_await accounts_.isUserActive(transaction, recipientId))) {
        co_return std::unexpected(Error::UserNotFound);
    }

    if (input.replyToMessageId) {
        if (auto chat = co_await chats_.findDirectChat(transaction, senderId, recipientId)) {
            co_return *chat;
        }
        co_return std::unexpected(Error::ResourceNotFound);
    }
    co_return co_await chats_.getOrCreateDirectChat(transaction, senderId, recipientId);
}

drogon::Task<std::expected<SendMessageResult, Error>> SendMessageUseCase::operator()(
    UserId senderId, const SendMessageInput& input, ConnectionId origin) const
{
    if (const auto error = validateInput(senderId, input)) {
        co_return std::unexpected(*error);
    }

    auto transaction = co_await transactions_.begin();
    co_await messages_.lockIdempotencyKey(*transaction, senderId, input.idempotencyKey);
    if (const auto saved = co_await messages_.findByIdempotencyKey(*transaction, senderId, input.idempotencyKey)) {
        const auto chat = co_await chats_.findById(*transaction, saved->chatId);
        if (!chat) {
            co_return std::unexpected(Error::InternalServerError);
        }
        co_await transaction->commit();
        co_return SendMessageResult{saved->id, saved->createdAt, chat->id, chat->type, saved->hasSensitiveData};
    }

    const auto chat = co_await resolveChat(*transaction, senderId, input);
    if (!chat) {
        co_return std::unexpected(chat.error());
    }

    MessageToInsert draft{
        .chatId = chat->id,
        .senderId = senderId,
        .body = input.body.value_or(std::string{}),
        .hasSensitiveData = input.hasSensitiveData,
        .replyToMessageId = input.replyToMessageId,
        .forwardedFromMessageId = std::nullopt,
        .forwardedFromSenderId = std::nullopt,
        .idempotencyKey = input.idempotencyKey,
    };
    std::optional<Message> replyTo;
    if (input.replyToMessageId) {
        replyTo = co_await messages_.findByIdInChat(*transaction, chat->id, *input.replyToMessageId);
        if (!replyTo) {
            co_return std::unexpected(Error::ResourceNotFound);
        }
        if (replyTo->deletedAt) {
            replyTo->body.clear();
        }
    } else if (input.forwardedFromMessageId) {
        auto source = co_await messages_.findByIdForMember(*transaction, *input.forwardedFromMessageId, senderId);
        if (!source || source->deletedAt) {
            co_return std::unexpected(Error::ResourceNotFound);
        }
        draft.body = std::move(source->body);
        draft.forwardedFromMessageId = source->id;
        draft.forwardedFromSenderId = source->forwardedFromSenderId.value_or(source->senderId);
    }

    const auto message = co_await messages_.insert(*transaction, draft);
    const auto memberIds = co_await chats_.findMemberIds(*transaction, chat->id);
    const SendMessageResult result{message.id, message.createdAt, chat->id, chat->type, message.hasSensitiveData};

    co_await transaction->commit();
    transaction.reset();
    realtimeGateway_.publishNewMessage(memberIds, message, replyTo, origin);
    co_return result;
}

} // конец Coo
