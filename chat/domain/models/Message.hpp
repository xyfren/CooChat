#pragma once

#include "Chat.hpp"
#include "common/UserId.hpp"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace Coo {

using MessageId = std::int64_t;

struct Message {
    using TimePoint = std::chrono::sys_time<std::chrono::microseconds>;

    MessageId id{};
    ChatId chatId{};
    UserId senderId{};
    std::string body;
    TimePoint createdAt{};
    std::optional<TimePoint> editedAt;
    std::optional<TimePoint> deletedAt;
    std::optional<MessageId> replyToMessageId;

    // непосредственый источник пересылки и первоначальный автор
    std::optional<MessageId> forwardedFromMessageId;
    std::optional<UserId> forwardedFromSenderId;
};

} // конец Coo
