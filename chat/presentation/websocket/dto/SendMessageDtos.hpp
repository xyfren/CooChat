#pragma once

#include "chat/domain/models/Message.hpp"
#include "common/UserId.hpp"

#include <cstdint>
#include <glaze/core/common.hpp>
#include <glaze/core/wrappers.hpp>
#include <optional>
#include <string>
#include <string_view>

namespace Coo {

struct SendMessageDto {
    struct Content {
        std::string body;
    };

    struct MessageReference {
        std::int64_t messageId;
    };

    std::optional<std::int64_t> chatId;
    std::optional<UserId> recipientId;
    std::optional<std::string> type;
    std::optional<Content> content;
    bool hasSensitiveData = false;
    std::optional<MessageReference> replyTo;
    std::optional<MessageReference> forwardedFrom;
};

struct SendMessageRequestDto {
    std::int64_t idempotencyKey;
    SendMessageDto message;
};

struct SendMessageSuccessDto {
    struct Message {
        MessageId id;
        std::string createdAt;
        bool hasSensitiveData;
    };

    struct Chat {
        ChatId id;
        std::string_view type;
    };

    Message message;
    Chat chat;
};

} // конец Coo

template<>
struct glz::meta<Coo::SendMessageDto::MessageReference> {
    using Dto = Coo::SendMessageDto::MessageReference;

    static constexpr auto value = glz::object(
        "messageId", glz::quoted_num<&Dto::messageId>
    );
};

template<>
struct glz::meta<Coo::SendMessageDto> {
    using Dto = Coo::SendMessageDto;

    static constexpr auto value = glz::object(
        "chatId", glz::quoted_num<&Dto::chatId>,
        "recipientId", glz::quoted_num<&Dto::recipientId>,
        "type", &Dto::type,
        "content", &Dto::content,
        "hasSensitiveData", &Dto::hasSensitiveData,
        "replyTo", &Dto::replyTo,
        "forwardedFrom", &Dto::forwardedFrom
    );

    static constexpr bool requires_key(std::string_view key, bool nullable)
    {
        return key != "hasSensitiveData" && !nullable;
    }
};

template<>
struct glz::meta<Coo::SendMessageRequestDto> {
    using Dto = Coo::SendMessageRequestDto;

    static constexpr auto value = glz::object(
        "idempotencyKey", glz::quoted_num<&Dto::idempotencyKey>,
        "message", &Dto::message
    );
};

template<>
struct glz::meta<Coo::SendMessageSuccessDto::Message> {
    using Dto = Coo::SendMessageSuccessDto::Message;
    static constexpr auto value = glz::object(
        "id", glz::quoted_num<&Dto::id>,
        "createdAt", &Dto::createdAt,
        "hasSensitiveData", &Dto::hasSensitiveData
    );
};

template<>
struct glz::meta<Coo::SendMessageSuccessDto::Chat> {
    using Dto = Coo::SendMessageSuccessDto::Chat;
    static constexpr auto value = glz::object(
        "id", glz::quoted_num<&Dto::id>,
        "type", &Dto::type
    );
};
