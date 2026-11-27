#pragma once

#include "chat/domain/models/Message.hpp"
#include "common/SessionHash.hpp"

#include <cstdint>
#include <optional>
#include <span>

namespace Coo {

using ConnectionId = std::uint64_t;

class IRealtimeGateway {
public:
    virtual ~IRealtimeGateway() = default;

    virtual void closeSession(UserId userId, const SessionHash& hash) = 0;

    virtual void publishNewMessage(std::span<const UserId> memberIds, const Message& message,
                                   const std::optional<Message>& replyTo,
                                   ConnectionId excludedConnection) noexcept = 0;
};

} // конец Coo
