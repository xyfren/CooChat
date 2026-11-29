#include "MessageRepository.hpp"
#include "common/TimePoint.hpp"
#include "common/database/transaction/PostgresTransaction.hpp"

#include <algorithm>
#include <format>
#include <stdexcept>
#include <string_view>

namespace Coo {

template<class T>
static std::optional<T> readOptional(const drogon::orm::Field& field)
{
    if (field.isNull()) {
        return std::nullopt;
    }
    return field.as<T>();
}

static Message readMessage(const drogon::orm::Row& row)
{
    return Message{
        .id = row["id"].as<MessageId>(),
        .chatId = row["chat_id"].as<ChatId>(),
        .senderId = row["sender_id"].as<UserId>(),
        .body = row["body"].as<std::string>(),
        .hasSensitiveData = row["has_sensitive_data"].as<bool>(),
        .createdAt = timePointFromUnixMicroseconds(row["created_us"].as<std::int64_t>()),
        .editedAt = readOptional<std::int64_t>(row["edited_us"]).transform(timePointFromUnixMicroseconds),
        .deletedAt = readOptional<std::int64_t>(row["deleted_us"]).transform(timePointFromUnixMicroseconds),
        .replyToMessageId = readOptional<MessageId>(row["reply_to_message_id"]),
        .forwardedFromMessageId = readOptional<MessageId>(row["forwarded_from_message_id"]),
        .forwardedFromSenderId = readOptional<UserId>(row["forwarded_from_sender_id"]),
    };
}

template<class... Args>
drogon::Task<std::optional<Message>> MessageRepository::findMessage(drogon::orm::Transaction& transaction,
                                                                     std::string_view condition, Args... args)
{
    const auto query = std::format(R"(
        SELECT m.id, m.chat_id, m.sender_id, m.body, m.has_sensitive_data, m.reply_to_message_id,
               m.forwarded_from_message_id, m.forwarded_from_sender_id,
               (EXTRACT(EPOCH FROM m.created_at) * 1000000)::bigint AS created_us,
               (EXTRACT(EPOCH FROM m.edited_at) * 1000000)::bigint AS edited_us,
               (EXTRACT(EPOCH FROM m.deleted_at) * 1000000)::bigint AS deleted_us
        FROM public.messages AS m
        WHERE {}
    )", condition);
    const drogon::orm::Result rows = co_await transaction.execSqlCoro(query, args...);
    if (rows.empty()) {
        co_return std::nullopt;
    }
    if (rows.size() != 1) {
        throw std::runtime_error("Ожидалась одна строка сообщения");
    }
    co_return readMessage(rows.front());
}

drogon::Task<std::vector<Message>> MessageRepository::findMessages(Common::ITransaction& transaction, ChatId chatId,
    std::uint32_t limit, std::optional<MessageId> before, std::optional<MessageId> after,
    std::optional<UserId> sensitiveDataSenderId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto query = std::format(R"(
        SELECT m.id, m.chat_id, m.sender_id, m.body, m.has_sensitive_data, m.reply_to_message_id,
               m.forwarded_from_message_id, m.forwarded_from_sender_id,
               (EXTRACT(EPOCH FROM m.created_at) * 1000000)::bigint AS created_us,
               (EXTRACT(EPOCH FROM m.edited_at) * 1000000)::bigint AS edited_us,
               (EXTRACT(EPOCH FROM m.deleted_at) * 1000000)::bigint AS deleted_us
        FROM public.messages AS m
        WHERE m.chat_id = $1 AND m.deleted_at IS NULL
          AND ($3::bigint IS NULL OR m.id < $3)
          AND ($4::bigint IS NULL OR m.id > $4)
          AND ($5::bigint IS NULL OR (m.sender_id = $5 AND m.has_sensitive_data))
        ORDER BY m.id {} LIMIT $2
    )", after ? "ASC" : "DESC");
    const auto rows = co_await native.execSqlCoro(query, chatId, static_cast<std::int64_t>(limit), before, after,
                                                sensitiveDataSenderId);
    std::vector<Message> messages;
    messages.reserve(rows.size());
    for (const auto row : rows) {
        messages.push_back(readMessage(row));
    }
    if (after) {
        std::ranges::reverse(messages);
    }
    co_return messages;
}

drogon::Task<> MessageRepository::lockIdempotencyKey(Common::ITransaction& transaction, UserId senderId,
                                            std::int64_t key) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto lockName = std::format("coochat:send-message:{}:{}", senderId, key);
    co_await native.execSqlCoro("SELECT pg_advisory_xact_lock(hashtextextended($1, 0))", lockName);
}

drogon::Task<std::optional<Message>> MessageRepository::findByIdempotencyKey(Common::ITransaction& transaction,
                                                                UserId senderId, std::int64_t key) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    co_return co_await findMessage(native, "m.sender_id = $1 AND m.idempotency_key = $2", senderId, key);
}

drogon::Task<std::optional<Message>> MessageRepository::findByIdInChat(Common::ITransaction& transaction, ChatId chatId,
                                                          MessageId messageId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    co_return co_await findMessage(native, "m.chat_id = $1 AND m.id = $2", chatId, messageId);
}

drogon::Task<std::optional<Message>> MessageRepository::findByIdForMember(Common::ITransaction& transaction,
                                                             MessageId messageId, UserId userId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    co_return co_await findMessage(native, R"(
            m.id = $1 AND EXISTS (
            SELECT 1 FROM public.members WHERE chat_id = m.chat_id AND user_id = $2
        ))", messageId, userId);
}

drogon::Task<Message> MessageRepository::insert(Common::ITransaction& transaction, const MessageToInsert& message) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    // Блокируем чат до выдачи ID и назначения времени сообщения
    const auto rows = co_await native.execSqlCoro(R"(
        WITH target_chat AS (
            SELECT id
            FROM public.chats
            WHERE id = $1
            FOR NO KEY UPDATE
        )
        INSERT INTO public.messages (
            chat_id, sender_id, body, reply_to_message_id, forwarded_from_message_id,
            forwarded_from_sender_id, idempotency_key, has_sensitive_data, created_at
        )
        SELECT id, $2, $3, $4, $5, $6, $7, $8, clock_timestamp() FROM target_chat
        RETURNING id, (EXTRACT(EPOCH FROM created_at) * 1000000)::bigint AS created_us
    )", message.chatId, message.senderId, message.body, message.replyToMessageId,
                     message.forwardedFromMessageId, message.forwardedFromSenderId, message.idempotencyKey,
                     message.hasSensitiveData);
    if (rows.size() != 1) {
        throw std::runtime_error("Ожидалась одна строка сообщения");
    }
    const auto row = rows.front();
    co_return Message{
        .id = row["id"].as<MessageId>(),
        .chatId = message.chatId,
        .senderId = message.senderId,
        .body = message.body,
        .hasSensitiveData = message.hasSensitiveData,
        .createdAt = timePointFromUnixMicroseconds(row["created_us"].as<std::int64_t>()),
        .editedAt = std::nullopt,
        .deletedAt = std::nullopt,
        .replyToMessageId = message.replyToMessageId,
        .forwardedFromMessageId = message.forwardedFromMessageId,
        .forwardedFromSenderId = message.forwardedFromSenderId,
    };
}

} // конец Coo
