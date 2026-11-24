#pragma once

#include "chat/domain/models/Chat.hpp"
#include "common/TimePoint.hpp"
#include "common/UserId.hpp"
#include "common/adapters/ITransaction.hpp"

#include <optional>
#include <vector>

namespace Coo {

class IChatRepository {
public:
    virtual ~IChatRepository() = default;

    virtual std::optional<Chat> findById(Common::ITransaction& transaction, ChatId chatId) const = 0;
    virtual std::optional<Chat> findForMember(Common::ITransaction& transaction, ChatId chatId,
                                             UserId userId) const = 0;
    virtual std::optional<Chat> findDirectChat(Common::ITransaction& transaction, UserId firstUserId,
                                              UserId secondUserId) const = 0;

    // при создании диалога добавляет обоих участников в той же транзакции
    virtual Chat getOrCreateDirectChat(Common::ITransaction& transaction, UserId senderId,
                                       UserId recipientId) const = 0;

    virtual std::vector<UserId> findMemberIds(Common::ITransaction& transaction, ChatId chatId) const = 0;

    // сохраняет более позднее время активности при параллельных отправках
    virtual void updateActivity(Common::ITransaction& transaction, ChatId chatId,
                                TimePoint createdAt) const = 0;
};

} // конец Coo
