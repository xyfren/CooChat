#include "ChatRepository.hpp"
#include "common/database/transaction/PqTransaction.hpp"

#include <algorithm>
#include <format>
#include <stdexcept>
#include <string>

namespace Coo {

static std::optional<Chat> readChat(const pqxx::result& rows)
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

std::optional<Chat> ChatRepository::findById(Common::ITransaction& transaction, ChatId chatId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    return readChat(native.exec(R"(
        SELECT id, type FROM public.chats WHERE id = $1
    )", pqxx::params{chatId}));
}

std::optional<Chat> ChatRepository::findForMember(Common::ITransaction& transaction, ChatId chatId,
                                                UserId userId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    return readChat(native.exec(R"(
        SELECT c.id, c.type
        FROM public.chats AS c
        JOIN public.members AS m ON m.chat_id = c.id
        WHERE c.id = $1 AND m.user_id = $2
    )", pqxx::params{chatId, userId}));
}

std::optional<Chat> ChatRepository::findDirectChat(Common::ITransaction& transaction, UserId firstUserId,
                                                  UserId secondUserId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto [lowId, highId] = std::minmax(firstUserId, secondUserId);
    return readChat(native.exec(R"(
        SELECT id, type FROM public.chats
        WHERE direct_user_low_id = $1 AND direct_user_high_id = $2
    )", pqxx::params{lowId, highId}));
}

Chat ChatRepository::getOrCreateDirectChat(Common::ITransaction& transaction, UserId senderId,
                                           UserId recipientId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto [lowId, highId] = std::minmax(senderId, recipientId);

    // при конфликте сохраняем прежнее время активности и получаем ID существующего чата
    const auto rows = native.exec(R"(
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
    )", pqxx::params{senderId, lowId, highId});
    return Chat{rows.one_row()[0].as<ChatId>(), Chat::Type::Direct};
}

std::vector<UserId> ChatRepository::findMemberIds(Common::ITransaction& transaction, ChatId chatId) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto rows = native.exec(R"(
        SELECT user_id FROM public.members WHERE chat_id = $1
    )", pqxx::params{chatId});

    std::vector<UserId> members;
    members.reserve(rows.size());
    for (const auto row : rows) {
        members.push_back(row[0].as<UserId>());
    }
    return members;
}

void ChatRepository::updateActivity(Common::ITransaction& transaction, ChatId chatId, TimePoint createdAt) const
{
    auto& native = dynamic_cast<PqTransaction&>(transaction).native();
    const auto timestamp = std::format("{:%FT%T}Z", createdAt);
    native.exec(R"(
        UPDATE public.chats SET updated_at = GREATEST(updated_at, $2::timestamptz)
        WHERE id = $1
    )", pqxx::params{chatId, timestamp});
}

} // конец Coo
