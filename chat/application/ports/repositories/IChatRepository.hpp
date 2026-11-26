#pragma once

#include "chat/application/dtos/ChatListItem.hpp"
#include "chat/domain/models/Chat.hpp"
#include "common/TimePoint.hpp"
#include "common/UserId.hpp"
#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>

#include <optional>
#include <vector>

namespace Coo {

class IChatRepository {
public:
    virtual ~IChatRepository() = default;

    virtual drogon::Task<std::vector<ChatListItem>> findUserChats(Common::ITransaction& transaction, UserId userId, std::uint32_t limit, std::int64_t offset) const = 0;

    virtual drogon::Task<std::optional<Chat>> findById(Common::ITransaction& transaction, ChatId chatId) const = 0;
    
    virtual drogon::Task<std::optional<Chat>> findForMember(Common::ITransaction& transaction, ChatId chatId, UserId userId) const = 0;
    
    virtual drogon::Task<std::optional<Chat>> findDirectChat(Common::ITransaction& transaction, UserId firstUserId, UserId secondUserId) const = 0;

    // при создании диалога добавляет обоих участников в той же транзакции
    virtual drogon::Task<Chat> getOrCreateDirectChat(Common::ITransaction& transaction, UserId senderId, UserId recipientId) const = 0;

    virtual drogon::Task<std::vector<UserId>> findMemberIds(Common::ITransaction& transaction, ChatId chatId) const = 0;

    // сохраняет более позднее время активности при параллельных отправках
    virtual drogon::Task<> updateActivity(Common::ITransaction& transaction, ChatId chatId, TimePoint createdAt) const = 0;
};

} // конец Coo
