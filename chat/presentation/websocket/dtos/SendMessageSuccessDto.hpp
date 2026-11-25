#pragma once

#include "chat/domain/models/Message.hpp"

#include <glaze/core/common.hpp>
#include <glaze/core/wrappers.hpp>

#include <string>
#include <string_view>

namespace Coo {

struct SendMessageSuccessDto {
    struct Message {
        MessageId id;
        std::string createdAt;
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
struct glz::meta<Coo::SendMessageSuccessDto::Message> {
    using Dto = Coo::SendMessageSuccessDto::Message;
    static constexpr auto value = glz::object(
        "id", glz::quoted_num<&Dto::id>,
        "createdAt", &Dto::createdAt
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
