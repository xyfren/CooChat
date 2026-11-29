#pragma once

#include "chat/domain/models/Message.hpp"
#include "common/adapters/ITransaction.hpp"

#include <drogon/utils/coroutine.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace Coo {

struct MessageToInsert {
    ChatId chatId;
    UserId senderId;
    std::string body;
    bool hasSensitiveData = false;
    std::optional<MessageId> replyToMessageId;
    std::optional<MessageId> forwardedFromMessageId;
    std::optional<UserId> forwardedFromSenderId;
    std::int64_t idempotencyKey;
};

class IMessageRepository {
public:
    virtual ~IMessageRepository() = default;

    virtual drogon::Task<std::vector<Message>> findMessages(Common::ITransaction& transaction, ChatId chatId,
        std::uint32_t limit, std::optional<MessageId> before, std::optional<MessageId> after,
        std::optional<UserId> sensitiveDataSenderId) const = 0;

    // блокировка для правильной отработки при повторах
    virtual drogon::Task<> lockIdempotencyKey(Common::ITransaction& transaction, UserId senderId, std::int64_t key) const = 0;

    virtual drogon::Task<std::optional<Message>> findByIdempotencyKey(Common::ITransaction& transaction, UserId senderId, std::int64_t key) const = 0;
    
    virtual drogon::Task<std::optional<Message>> findByIdInChat( Common::ITransaction& transaction, ChatId chatId, MessageId messageId) const = 0;
    
    virtual drogon::Task<std::optional<Message>> findByIdForMember(Common::ITransaction& transaction, MessageId messageId, UserId userId) const = 0;
    
    virtual drogon::Task<Message> insert(Common::ITransaction& transaction, const MessageToInsert& message) const = 0;
};

} // конец Coo
