#pragma once

#include "chat/application/ports/repositories/IMessageRepository.hpp"

#include <string_view>

namespace pqxx {
class params;
class transaction_base;
}

namespace Coo {

class MessageRepository final : public IMessageRepository {
public:
    void lockIdempotencyKey(Common::ITransaction& transaction, UserId senderId, std::int64_t key) const override;
    
    std::optional<Message> findByIdempotencyKey(Common::ITransaction& transaction, UserId senderId, std::int64_t key) const override;
    
    std::optional<Message> findByIdInChat(Common::ITransaction& transaction, ChatId chatId, MessageId messageId) const override;
    
    std::optional<Message> findByIdForMember(Common::ITransaction& transaction, MessageId messageId, UserId userId) const override;
    
    Message insert(Common::ITransaction& transaction, const MessageToInsert& message) const override;

private:
    static std::optional<Message> findMessage(pqxx::transaction_base& transaction, std::string_view condition, const pqxx::params& params);
};

} // конец Coo
