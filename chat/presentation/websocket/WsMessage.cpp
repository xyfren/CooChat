#include "WsMessage.hpp"

#include "common/presentation/dtos/Dto.hpp"
#include "common/presentation/utils/RequestId.hpp"

#include <glaze/core/custom.hpp>

#include <string_view>
#include <unordered_map>
#include <utility>

template<>
struct glz::meta<Coo::WsMessage> {
    using Message = Coo::WsMessage;
    using Type = Message::Type;
    using Action = Message::Action;

    static constexpr auto readType = [](Message& message, const std::string& value) {
        if (value == "request") {
            message.type = Type::Request;
        } else if (value == "event") {
            message.type = Type::Event;
        } else {
            message.type = Type::Unknown;
        }
    };

    static constexpr auto readAction = [](Message& message, const std::string& value) {
        static const std::unordered_map<std::string_view, Action> actions{
            {"SEND_MESSAGE", Action::SendMessage},
        };

        const auto action = actions.find(value);
        message.action = (action == actions.end()) ? Action::Unknown : action->second;
    };

    static constexpr auto readId = [](Message& message, std::string value) {
        message.id = std::move(value);
    };

    static constexpr auto value = glz::object(
        "type", glz::custom<readType, nullptr>,
        "id", glz::custom<readId, nullptr>,
        "action", glz::custom<readAction, nullptr>,
        "payload", &Message::payload
    );

    static constexpr bool requires_key(std::string_view key, bool)
    {
        return key != "id";
    }
};

namespace Coo {

std::expected<WsMessage, Common::Error> parseWsMessage(std::string_view message)
{
    using Common::Error;

    auto parsed = parseDto<WsMessage>(message);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    if (parsed->type == WsMessage::Type::Unknown) {
        return std::unexpected(Error::InvalidFieldValue);
    }
    if (parsed->type == WsMessage::Type::Request) {
        if (!parsed->id) {
            return std::unexpected(Error::MissingRequiredFields);
        }
        if (!Common::validRequestId(*parsed->id)) {
            return std::unexpected(Error::InvalidWsRequestId);
        }
    } else if (parsed->id) {
        return std::unexpected(Error::InvalidFieldValue);
    }

    if (parsed->action == WsMessage::Action::Unknown) {
        return std::unexpected(Error::UnknownRequestType);
    }

    return parsed;
}

} // конец Coo
