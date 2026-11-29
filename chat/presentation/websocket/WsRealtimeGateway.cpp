#include "WsRealtimeGateway.hpp"

#include "dto/NewMessageEventDto.hpp"
#include "common/presentation/utils/FormatTime.hpp"

#include <glaze/glaze.hpp>
#include <trantor/utils/Logger.h>

#include <utility>

namespace Coo {
namespace {

struct EventJsonOptions : glz::opts {
    bool escape_control_characters = true;
    bool skip_null_members = true;
};

} // конец безымянного пространства имён

void WsRealtimeGateway::closeSession(UserId userId, const SessionHash& hash)
{
    for (const auto& connection : hub_.takeSessionConnections(userId, hash)) {
        connection->forceClose();
    }
}

void WsRealtimeGateway::publishNewMessage(std::span<const UserId> memberIds, const Message& message,
                                          const std::optional<Message>& replyTo,
                                          ConnectionId excludedConnection) noexcept try
{
    const auto connections = hub_.collectRecipientConnections(memberIds, excludedConnection);
    if (connections.empty()) {
        return;
    }

    NewMessageEventDto::Message dto{
        .id = message.id,
        .chatId = message.chatId,
        .senderId = message.senderId,
        .content = {message.body},
        .createdAt = Common::formatApiTime(message.createdAt),
        .isEdited = message.editedAt.has_value(),
    };
    if (replyTo) {
        NewMessageEventDto::ReplyTo preview{
            .id = replyTo->id,
            .senderId = replyTo->senderId,
            .isDeleted = replyTo->deletedAt.has_value(),
        };
        if (!preview.isDeleted) {
            preview.content = NewMessageEventDto::Content{replyTo->body};
        }
        dto.replyTo = std::move(preview);
    }
    else if (message.forwardedFromSenderId) {
        dto.forwardedFrom = NewMessageEventDto::ForwardedFrom{*message.forwardedFromSenderId};
    }

    NewMessageEventDto event{.payload = {std::move(dto)}};
    const auto json = glz::write<EventJsonOptions{}>(event);
    event.payload.message.hasSensitiveData = message.hasSensitiveData;
    const auto authorJson = glz::write<EventJsonOptions{}>(event);
    if (!json || !authorJson) {
        LOG_ERROR << "Не получилось сериализовать NEW_MESSAGE " << message.id;
        return;
    }

    for (const auto& recipient : connections) {
        try {
            if (recipient.connection->connected()) {
                recipient.connection->send(recipient.userId == message.senderId ? *authorJson : *json);
            }
        } catch (...) {
            LOG_ERROR << "Не получилось доставить NEW_MESSAGE " << message.id;
        }
    }
} catch (...) {
    LOG_ERROR << "Не получилось опубликовать NEW_MESSAGE " << message.id;
}

} // конец Coo
