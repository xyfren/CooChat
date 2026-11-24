#pragma once

#include "chat/domain/models/Message.hpp"
#include "common/adapters/ITransaction.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace Coo {

struct MessageToInsert {
    ChatId chatId;
    UserId senderId;
    std::string body;
    std::optional<MessageId> replyToMessageId;
    std::optional<MessageId> forwardedFromMessageId;
    std::optional<UserId> forwardedFromSenderId;
    std::int64_t idempotencyKey;
};

class IMessageRepository {
public:
    virtual ~IMessageRepository() = default;

    // блокировка для правильной отработки при повторах
    virtual void lockIdempotencyKey(Common::ITransaction& transaction, UserId senderId,
                                    std::int64_t key) const = 0;

    virtual std::optional<Message> findByIdempotencyKey(Common::ITransaction& transaction,
                                                        UserId senderId, std::int64_t key) const = 0;
    virtual std::optional<Message> findByIdInChat(Common::ITransaction& transaction, ChatId chatId,
                                                 MessageId messageId) const = 0;
    virtual std::optional<Message> findByIdForMember(Common::ITransaction& transaction, MessageId messageId,
                                                    UserId userId) const = 0;
    virtual Message insert(Common::ITransaction& transaction, const MessageToInsert& message) const = 0;
};

} // конец Coo
