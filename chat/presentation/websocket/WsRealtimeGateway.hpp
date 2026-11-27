#pragma once

#include "WsHub.hpp"
#include "chat/application/ports/IRealtimeGateway.hpp"

namespace Coo {

class WsRealtimeGateway final : public IRealtimeGateway {
public:
    explicit WsRealtimeGateway(WsHub& hub) : hub_(hub)
    {
    }

    void closeSession(UserId userId, const SessionHash& hash) override;

    void publishNewMessage(std::span<const UserId> memberIds, const Message& message,
                           const std::optional<Message>& replyTo,
                           ConnectionId excludedConnection) noexcept override;

private:
    WsHub& hub_;
};

} // конец Coo
