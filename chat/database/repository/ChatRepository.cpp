#include "ChatRepository.hpp"
#include "common/database/transaction/PostgresTransaction.hpp"

#include <algorithm>
#include <format>
#include <stdexcept>
#include <string>

namespace Coo {

static std::optional<Chat> readChat(const drogon::orm::Result& rows)
{
    if (rows.empty()) {
        return std::nullopt;
    }

    const auto row = rows.front();
    const auto id = row["id"].as<ChatId>();
    const auto type = row["type"].as<std::string>();
    if (type == "direct") {
        return Chat{id, Chat::Type::Direct};
    }
    if (type == "group") {
        return Chat{id, Chat::Type::Group};
    }
    throw std::runtime_error("Неизвестный тип чата в БД");
}

drogon::Task<std::vector<ChatListItem>> ChatRepository::findUserChats(
    Common::ITransaction& transaction, UserId userId, std::uint32_t limit, std::int64_t offset) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto rows = co_await native.execSqlCoro(R"(
        SELECT c.id, c.type, COALESCE(c.name, '') AS name,
               COALESCE(c.avatar_url, '') AS avatar_url,
               CASE WHEN c.type = 'direct' THEN
                   CASE WHEN c.direct_user_low_id = $1
                       THEN c.direct_user_high_id ELSE c.direct_user_low_id END
               END AS peer_id
        FROM public.chats AS c
        JOIN public.members AS m ON m.chat_id = c.id
        WHERE m.user_id = $1
        ORDER BY c.updated_at DESC, c.id DESC
        LIMIT $2 OFFSET $3
    )", userId, static_cast<std::int64_t>(limit), offset);

    std::vector<ChatListItem> chats;
    chats.reserve(rows.size());
    for (const auto row : rows) {
        chats.push_back({
            .id = row["id"].as<ChatId>(),
            .type = row["type"].as<std::string>() == "direct" ? Chat::Type::Direct : Chat::Type::Group,
            .name = row["name"].as<std::string>(),
            .avatarUrl = row["avatar_url"].as<std::string>(),
            .peerId = row["peer_id"].isNull() ? std::nullopt : std::optional{row["peer_id"].as<UserId>()},
        });
    }
    co_return chats;
}

drogon::Task<std::optional<Chat>> ChatRepository::findById(Common::ITransaction& transaction, ChatId chatId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    co_return readChat(co_await native.execSqlCoro(R"(
        SELECT id, type FROM public.chats WHERE id = $1
    )", chatId));
}

drogon::Task<std::optional<Chat>> ChatRepository::findForMember(Common::ITransaction& transaction, ChatId chatId,
                                                UserId userId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    co_return readChat(co_await native.execSqlCoro(R"(
        SELECT c.id, c.type
        FROM public.chats AS c
        JOIN public.members AS m ON m.chat_id = c.id
        WHERE c.id = $1 AND m.user_id = $2
    )", chatId, userId));
}

drogon::Task<std::optional<Chat>> ChatRepository::findDirectChat(Common::ITransaction& transaction, UserId firstUserId,
                                                  UserId secondUserId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto [lowId, highId] = std::minmax(firstUserId, secondUserId);
    co_return readChat(co_await native.execSqlCoro(R"(
        SELECT id, type FROM public.chats
        WHERE direct_user_low_id = $1 AND direct_user_high_id = $2
    )", lowId, highId));
}

drogon::Task<Chat> ChatRepository::getOrCreateDirectChat(Common::ITransaction& transaction, UserId senderId,
                                           UserId recipientId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto [lowId, highId] = std::minmax(senderId, recipientId);

    // при конфликте сохраняем прежнее время активности и получаем ID существующего чата
    const auto rows = co_await native.execSqlCoro(R"(
        WITH direct_chat AS (
            INSERT INTO public.chats (type, created_by, direct_user_low_id, direct_user_high_id)
            VALUES ('direct', $1, $2, $3)
            ON CONFLICT ON CONSTRAINT chats_direct_pair_unique
            DO UPDATE SET updated_at = chats.updated_at
            RETURNING id
        ), added_members AS (
            INSERT INTO public.members (chat_id, user_id)
            SELECT direct_chat.id, member.user_id
            FROM direct_chat CROSS JOIN (VALUES ($2::bigint), ($3::bigint)) AS member(user_id)
            ON CONFLICT (chat_id, user_id) DO NOTHING
        )
        SELECT id FROM direct_chat
    )", senderId, lowId, highId);
    if (rows.size() != 1) {
        throw std::runtime_error("Ожидалась одна строка личного чата");
    }
    co_return Chat{rows.front()[0].as<ChatId>(), Chat::Type::Direct};
}

drogon::Task<std::vector<UserId>> ChatRepository::findMemberIds(Common::ITransaction& transaction, ChatId chatId) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto rows = co_await native.execSqlCoro(R"(
        SELECT user_id FROM public.members WHERE chat_id = $1
    )", chatId);

    std::vector<UserId> members;
    members.reserve(rows.size());
    for (const auto row : rows) {
        members.push_back(row[0].as<UserId>());
    }
    co_return members;
}

drogon::Task<> ChatRepository::updateActivity(Common::ITransaction& transaction, ChatId chatId, TimePoint createdAt) const
{
    auto& native = dynamic_cast<PostgresTransaction&>(transaction).native();
    const auto timestamp = std::format("{:%FT%T}Z", createdAt);
    co_await native.execSqlCoro(R"(
        UPDATE public.chats SET updated_at = GREATEST(updated_at, $2::timestamptz)
        WHERE id = $1
    )", chatId, timestamp);
}

} // конец Coo
