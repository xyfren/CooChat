#pragma once

#include "chat/domain/models/Message.hpp"

#include <glaze/core/common.hpp>
#include <glaze/core/wrappers.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace Coo {

struct NewMessageEventDto {
    // Текст заимствуется только на время синхронной сериализации события.
    struct Content {
        std::string_view body;
    };

    struct ReplyTo {
        MessageId id;
        UserId senderId;
        std::string_view type = "text";
        bool isDeleted;
        std::optional<Content> content;
    };

    struct ForwardedFrom {
        UserId senderId;
    };

    struct Message {
        MessageId id;
        ChatId chatId;
        UserId senderId;
        std::string_view type = "text";
        Content content;
        std::optional<bool> hasSensitiveData; // включается только в событие для автора сообщения.
        std::string createdAt;
        bool isEdited;
        std::optional<ReplyTo> replyTo;
        std::optional<ForwardedFrom> forwardedFrom;
    };

    struct Payload {
        Message message;
    };

    std::string_view type = "event";
    std::string_view action = "NEW_MESSAGE";
    Payload payload;
};

} // конец Coo

template<>
struct glz::meta<Coo::NewMessageEventDto::ReplyTo> {
    using Dto = Coo::NewMessageEventDto::ReplyTo;
    static constexpr auto value = glz::object(
        "id", glz::quoted_num<&Dto::id>,
        "senderId", glz::quoted_num<&Dto::senderId>,
        "type", &Dto::type,
        "isDeleted", &Dto::isDeleted,
        "content", &Dto::content
    );
};

template<>
struct glz::meta<Coo::NewMessageEventDto::ForwardedFrom> {
    using Dto = Coo::NewMessageEventDto::ForwardedFrom;
    static constexpr auto value = glz::object(
        "senderId", glz::quoted_num<&Dto::senderId>
    );
};

template<>
struct glz::meta<Coo::NewMessageEventDto::Message> {
    using Dto = Coo::NewMessageEventDto::Message;
    static constexpr auto value = glz::object(
        "id", glz::quoted_num<&Dto::id>,
        "chatId", glz::quoted_num<&Dto::chatId>,
        "senderId", glz::quoted_num<&Dto::senderId>,
        "type", &Dto::type,
        "content", &Dto::content,
        "hasSensitiveData", &Dto::hasSensitiveData,
        "createdAt", &Dto::createdAt,
        "isEdited", &Dto::isEdited,
        "replyTo", &Dto::replyTo,
        "forwardedFrom", &Dto::forwardedFrom
    );
};
