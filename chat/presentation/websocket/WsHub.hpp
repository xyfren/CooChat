#pragma once

#include "chat/application/ports/IRealtimeGateway.hpp"

#include <drogon/WebSocketConnection.h>

#include <map>
#include <memory>
#include <mutex>
#include <span>
#include <unordered_map>
#include <vector>

namespace Coo {

class WsHub {
public:
    ConnectionId addCheckingSession(const SessionHash& hash);
    void eraseCheckingSession(const SessionHash& hash, ConnectionId connectionId);
    
    bool activateSession(UserId userId, const SessionHash& hash, ConnectionId connectionId, const drogon::WebSocketConnectionPtr& connection);
    
    void remove(UserId userId, ConnectionId connectionId);
    
    bool hasConnection(UserId userId, ConnectionId connectionId);
    
    std::vector<drogon::WebSocketConnectionPtr> getSessionConnections(UserId userId, const SessionHash& hash);
    
    std::vector<drogon::WebSocketConnectionPtr> collectRecipientConnections(
        std::span<const UserId> memberIds, ConnectionId excludedConnection);

private:
    struct Registration {
        ConnectionId id;
        std::weak_ptr<drogon::WebSocketConnection> connection;
        SessionHash hash;
    };

    std::mutex mutex_;
    ConnectionId nextId_ = 1;
    std::map<SessionHash, std::vector<Registration>> checking_;
    std::unordered_map<UserId, std::vector<Registration>> connections_;
};

} // конец Coo
