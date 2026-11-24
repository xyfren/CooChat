#pragma once

#include "chat/application/ports/repositories/IChatRepository.hpp"

namespace Coo {

class ChatRepository final : public IChatRepository {
public:
    std::optional<Chat> findById(Common::ITransaction& transaction, ChatId chatId) const override;

    std::optional<Chat> findForMember(Common::ITransaction& transaction, ChatId chatId,UserId userId) const override;
    
    std::optional<Chat> findDirectChat(Common::ITransaction& transaction, UserId firstUserId, UserId secondUserId) const override;
    
    Chat getOrCreateDirectChat(Common::ITransaction& transaction, UserId senderId, UserId recipientId) const override;
    
    std::vector<UserId> findMemberIds(Common::ITransaction& transaction, ChatId chatId) const override;
    
    void updateActivity(Common::ITransaction& transaction, ChatId chatId, TimePoint createdAt) const override;
};

} // конец Coo
