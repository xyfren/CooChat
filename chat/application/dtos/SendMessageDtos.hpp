#pragma once

#include "chat/domain/models/Message.hpp"
#include "common/TimePoint.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace Coo {

struct SendMessageInput {
    std::int64_t idempotencyKey{};
    std::optional<ChatId> chatId;
    std::optional<UserId> recipientId;
    std::optional<std::string> type;
    std::optional<std::string> body;
    std::optional<MessageId> replyToMessageId;
    std::optional<MessageId> forwardedFromMessageId;
};

struct SendMessageResult {
    MessageId messageId;
    TimePoint createdAt;
    ChatId chatId;
    Chat::Type chatType;
};

} // конец Coo
