#pragma once

#include "chat/application/ports/IRealtimeGateway.hpp"

#include <drogon/WebSocketConnection.h>

#include <memory>
#include <mutex>
#include <span>
#include <unordered_map>
#include <vector>

namespace Coo {

class WsHub {
public:
    ConnectionId add(UserId userId, const drogon::WebSocketConnectionPtr& connection);
    void remove(UserId userId, ConnectionId connectionId);
    std::vector<drogon::WebSocketConnectionPtr> collectRecipientConnections(
        std::span<const UserId> memberIds, ConnectionId excludedConnection);

private:
    struct Registration {
        ConnectionId id;
        std::weak_ptr<drogon::WebSocketConnection> connection;
    };

    std::mutex mutex_;
    ConnectionId nextId_ = 1;
    std::unordered_map<UserId, std::vector<Registration>> connections_;
};

} // конец Coo
