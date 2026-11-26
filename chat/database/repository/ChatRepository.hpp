#pragma once

#include "chat/application/ports/repositories/IChatRepository.hpp"

namespace Coo {

class ChatRepository final : public IChatRepository {
public:
    drogon::Task<std::vector<ChatListItem>> findUserChats(Common::ITransaction& transaction, UserId userId, std::uint32_t limit, std::int64_t offset) const override;

    drogon::Task<std::optional<Chat>> findById(Common::ITransaction& transaction, ChatId chatId) const override;

    drogon::Task<std::optional<Chat>> findForMember(
        Common::ITransaction& transaction, ChatId chatId, UserId userId) const override;

    drogon::Task<std::optional<Chat>> findDirectChat(
        Common::ITransaction& transaction, UserId firstUserId, UserId secondUserId) const override;

    drogon::Task<Chat> getOrCreateDirectChat(
        Common::ITransaction& transaction, UserId senderId, UserId recipientId) const override;

    drogon::Task<std::vector<UserId>> findMemberIds(Common::ITransaction& transaction, ChatId chatId) const override;

    drogon::Task<> updateActivity(Common::ITransaction& transaction, ChatId chatId, TimePoint createdAt) const override;
};

} // конец Coo
