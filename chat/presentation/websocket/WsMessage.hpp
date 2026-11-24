#pragma once

#include "common/Error.hpp"

#include <glaze/core/common.hpp>

#include <expected>
#include <optional>
#include <string>
#include <string_view>

namespace Coo {

struct WsMessage {
    enum class Type {
        Unknown,
        Request,
        Event,
    };

    enum class Action {
        Unknown = 0,
        SendMessage,
    };

    Type type = Type::Unknown;
    std::optional<std::string> id;
    Action action = Action::Unknown;
    // Ссылается на входное сообщение. Разбирается до передачи работы в другой поток.
    glz::raw_json_view payload;
};

std::expected<WsMessage, Common::Error> parseWsMessage(std::string_view message);

} // конец Coo
