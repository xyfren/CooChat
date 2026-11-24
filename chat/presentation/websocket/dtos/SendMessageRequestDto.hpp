#pragma once

#include "common/UserId.hpp"

#include <glaze/core/custom.hpp>
#include <glaze/core/meta.hpp>
#include <glaze/core/wrappers.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace Coo {

struct SendTextMessageDto {
    struct Content {
        std::string body;
    };

    struct ReplyTo {
        std::int64_t messageId;
    };

    std::optional<std::int64_t> chatId;
    std::optional<UserId> recipientId;
    std::string type;
    Content content;
    std::optional<ReplyTo> replyTo;
};

struct SendMessageRequestDto {
    std::int64_t idempotencyKey;
    SendTextMessageDto message;
};

} // конец Coo

template<>
struct glz::meta<Coo::SendTextMessageDto::ReplyTo> {
    using Dto = Coo::SendTextMessageDto::ReplyTo;

    static constexpr auto value = glz::object(
        "messageId", glz::quoted_num<&Dto::messageId>
    );
};

template<>
struct glz::meta<Coo::SendTextMessageDto> {
    using Dto = Coo::SendTextMessageDto;

    static constexpr auto readReplyTo = [](Dto& dto, Dto::ReplyTo replyTo) {
        dto.replyTo = replyTo;
    };

    static constexpr auto value = glz::object(
        "chatId", glz::quoted_num<&Dto::chatId>,
        "recipientId", glz::quoted_num<&Dto::recipientId>,
        "type", &Dto::type,
        "content", &Dto::content,
        "replyTo", glz::custom<readReplyTo, nullptr>
    );

    // Адресат и replyTo могут отсутствовать, но при наличии должны иметь заданный тип.
    static constexpr bool requires_key(std::string_view key, bool)
    {
        return key == "type" || key == "content";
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
