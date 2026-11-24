#include "MessageRepository.hpp"
#include "common/TimePoint.hpp"
#include "common/database/transaction/PqTransaction.hpp"

#include <format>
#include <string_view>

namespace Coo {

std::optional<Message> MessageRepository::findMessage(pqxx::transaction_base& transaction,
                                                      std::string_view condition, const pqxx::params& params)
{
    // У всех поисков одна проекция. Условия заданы в коде, значения передаются параметрами.
    const auto query = std::format(R"(
        SELECT m.id, m.chat_id, m.sender_id, m.body, m.reply_to_message_id,
               m.forwarded_from_message_id, m.forwarded_from_sender_id,
               (EXTRACT(EPOCH FROM m.created_at) * 1000000)::bigint AS created_us,
               (EXTRACT(EPOCH FROM m.edited_at) * 1000000)::bigint AS edited_us,
               (EXTRACT(EPOCH FROM m.deleted_at) * 1000000)::bigint AS deleted_us
        FROM public.messages AS m
        WHERE {}
    )", condition);
    const auto rows = transaction.exec(query, params);
    if (rows.empty()) {
        return std::nullopt;
    }

    const auto row = rows.one_row();
    return Message{
        .id = row["id"].as<MessageId>(),
        .chatId = row["chat_id"].as<ChatId>(),
        .senderId = row["sender_id"].as<UserId>(),
        .body = row["body"].as<std::string>(),
        .createdAt = timePointFromUnixMicroseconds(row["created_us"].as<std::int64_t>()),
        .editedAt = row["edited_us"].as<std::optional<std::int64_t>>().transform(timePointFromUnixMicroseconds),
        .deletedAt = row["deleted_us"].as<std::optional<std::int64_t>>().transform(timePointFromUnixMicroseconds),
        .replyToMessageId = row["reply_to_message_id"].as<std::optional<MessageId>>(),
        .forwardedFromMessageId = row["forwarded_from_message_id"].as<std::optional<MessageId>>(),
        .forwardedFromSenderId = row["forwarded_from_sender_id"].as<std::optional<UserId>>(),
    };
}

void MessageRepository::lockIdempotencyKey(Common::ITransaction& transaction, UserId senderId,
                                            std::int64_t key) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto lockName = std::format("coochat:send-message:{}:{}", senderId, key);
    native.exec("SELECT pg_advisory_xact_lock(hashtextextended($1, 0))", pqxx::params{lockName});
}

std::optional<Message> MessageRepository::findByIdempotencyKey(Common::ITransaction& transaction,
                                                                UserId senderId, std::int64_t key) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    return findMessage(native, "m.sender_id = $1 AND m.idempotency_key = $2", pqxx::params{senderId, key});
}

std::optional<Message> MessageRepository::findByIdInChat(Common::ITransaction& transaction, ChatId chatId,
                                                          MessageId messageId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    return findMessage(native, "m.chat_id = $1 AND m.id = $2", pqxx::params{chatId, messageId});
}

std::optional<Message> MessageRepository::findByIdForMember(Common::ITransaction& transaction,
                                                             MessageId messageId, UserId userId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    return findMessage(native, R"(
            m.id = $1 AND EXISTS (
            SELECT 1 FROM public.members WHERE chat_id = m.chat_id AND user_id = $2
        ))", pqxx::params{messageId, userId});
}

Message MessageRepository::insert(Common::ITransaction& transaction, const MessageToInsert& message) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto rows = native.exec(R"(
        INSERT INTO public.messages (
            chat_id, sender_id, body, reply_to_message_id, forwarded_from_message_id,
            forwarded_from_sender_id, idempotency_key
        ) VALUES ($1, $2, $3, $4, $5, $6, $7)
        RETURNING id, (EXTRACT(EPOCH FROM created_at) * 1000000)::bigint AS created_us
    )", pqxx::params{message.chatId, message.senderId, message.body, message.replyToMessageId,
                     message.forwardedFromMessageId, message.forwardedFromSenderId, message.idempotencyKey});
    const auto row = rows.one_row();
    return Message{
        .id = row["id"].as<MessageId>(),
        .chatId = message.chatId,
        .senderId = message.senderId,
        .body = message.body,
        .createdAt = timePointFromUnixMicroseconds(row["created_us"].as<std::int64_t>()),
        .editedAt = std::nullopt,
        .deletedAt = std::nullopt,
        .replyToMessageId = message.replyToMessageId,
        .forwardedFromMessageId = message.forwardedFromMessageId,
        .forwardedFromSenderId = message.forwardedFromSenderId,
    };
}

} // конец Coo
