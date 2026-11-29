#pragma once

#include "chat/application/ports/IRealtimeGateway.hpp"
#include "common/TimePoint.hpp"

#include <drogon/WebSocketConnection.h>

#include <map>
#include <memory>
#include <mutex>
#include <span>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Coo {

class WsHub {
public:
    struct RecipientConnection {
        UserId userId;
        drogon::WebSocketConnectionPtr connection;
    };

    ConnectionId addPending(UserId userId, const SessionHash& hash, TimePoint expiresAt,
                            const drogon::WebSocketConnectionPtr& connection);

    bool admit(UserId userId, ConnectionId connectionId, TimePoint expiresAt);
    
    void remove(UserId userId, ConnectionId connectionId);
    
    bool isActive(UserId userId, ConnectionId connectionId);
    
    std::vector<drogon::WebSocketConnectionPtr> takeSessionConnections(UserId userId, const SessionHash& hash);

    std::vector<drogon::WebSocketConnectionPtr> takeExpiredConnections(TimePoint now);
    
    std::vector<RecipientConnection> collectRecipientConnections(
        std::span<const UserId> memberIds, ConnectionId excludedConnection);

private:
    struct Registration {
        ConnectionId id;
        std::weak_ptr<drogon::WebSocketConnection> connection;
        SessionHash hash;
        std::multimap<TimePoint, std::pair<UserId, ConnectionId>>::iterator expiration;
        bool active = false;
    };

    std::mutex mutex_;
    ConnectionId nextId_ = 1;
    std::unordered_map<UserId, std::vector<Registration>> connections_;
    std::multimap<TimePoint, std::pair<UserId, ConnectionId>> expirations_;
};

} // конец Coo
