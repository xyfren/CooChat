#pragma once

#include "chat/application/ports/repositories/IMessageRepository.hpp"

#include <string_view>

namespace drogon::orm {
class Transaction;
}

namespace Coo {

class MessageRepository final : public IMessageRepository {
public:
    drogon::Task<std::vector<Message>> findMessages(Common::ITransaction& transaction, ChatId chatId,
        std::uint32_t limit, std::optional<MessageId> before, std::optional<MessageId> after,
        std::optional<UserId> sensitiveDataSenderId) const override;

    drogon::Task<> lockIdempotencyKey(Common::ITransaction& transaction, UserId senderId, std::int64_t key) const override;

    drogon::Task<std::optional<Message>> findByIdempotencyKey(Common::ITransaction& transaction, UserId senderId, std::int64_t key) const override;

    drogon::Task<std::optional<Message>> findByIdInChat(Common::ITransaction& transaction, ChatId chatId, MessageId messageId) const override;

    drogon::Task<std::optional<Message>> findByIdForMember(Common::ITransaction& transaction, MessageId messageId, UserId userId) const override;

    drogon::Task<Message> insert(Common::ITransaction& transaction, const MessageToInsert& message) const override;

private:
    template<class... Args>
    static drogon::Task<std::optional<Message>> findMessage(drogon::orm::Transaction& transaction, std::string_view condition, Args... args);
};

} // конец Coo
