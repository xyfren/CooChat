#pragma once

#include <optional>
#include <string>
#include <vector>

namespace Coo {

struct ChatMessagesResponseDto {
    struct Message {
        std::string id;
        std::string senderId;
        std::string type = "text";
        std::string body;
        std::optional<bool> hasSensitiveData; // Личная отметка — только для автора сообщения.
        std::string createdAt;
        std::string updatedAt;
        std::vector<std::string> attachments;
        std::optional<std::string> replyToMessageId;
        std::optional<std::string> forwardedFromMessageId;
        std::optional<std::string> forwardedFromUserId;
    };

    struct Success {
        std::vector<Message> messages;
    };

    Success success;
};

} // конец Coo
