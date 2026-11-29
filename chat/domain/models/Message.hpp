#pragma once

#include "Chat.hpp"
#include "common/TimePoint.hpp"
#include "common/UserId.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace Coo {

using MessageId = std::int64_t;

struct Message {
    MessageId id{};
    ChatId chatId{};
    UserId senderId{};
    std::string body;
    // Личная отметка отправителя; не раскрывается другим участникам чата.
    bool hasSensitiveData = false;
    TimePoint createdAt{};
    std::optional<TimePoint> editedAt;
    std::optional<TimePoint> deletedAt;
    std::optional<MessageId> replyToMessageId;

    // непосредственый источник пересылки и первоначальный автор
    std::optional<MessageId> forwardedFromMessageId;
    std::optional<UserId> forwardedFromSenderId;
};

} // конец Coo
