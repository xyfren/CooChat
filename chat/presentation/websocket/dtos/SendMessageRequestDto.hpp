#pragma once

#include "common/UserId.hpp"

#include <glaze/core/common.hpp>
#include <glaze/core/wrappers.hpp>

#include <cstdint>
#include <optional>
#include <string>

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
    std::optional<MessageReference> replyTo;
    std::optional<MessageReference> forwardedFrom;
};

struct SendMessageRequestDto {
    std::int64_t idempotencyKey;
    SendMessageDto message;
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
        "replyTo", &Dto::replyTo,
        "forwardedFrom", &Dto::forwardedFrom
    );
};

template<>
struct glz::meta<Coo::SendMessageRequestDto> {
    using Dto = Coo::SendMessageRequestDto;

    static constexpr auto value = glz::object(
        "idempotencyKey", glz::quoted_num<&Dto::idempotencyKey>,
        "message", &Dto::message
    );
};
