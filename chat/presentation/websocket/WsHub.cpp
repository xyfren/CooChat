#include "WsHub.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace Coo {

ConnectionId WsHub::add(UserId userId, const drogon::WebSocketConnectionPtr& connection)
{
    const std::lock_guard lock(mutex_);
    if (nextId_ == 0) {
        throw std::overflow_error("Закончились идентификаторы подключений WebSocket");
    }
    const auto id = nextId_++;
    connections_[userId].push_back({id, connection});
    return id;
}

void WsHub::remove(UserId userId, ConnectionId connectionId)
{
    const std::lock_guard lock(mutex_);
    const auto user = connections_.find(userId);
    if (user == connections_.end()) {
        return;
    }

    auto& sockets = user->second;
    std::erase_if(sockets, [connectionId](const Registration& registered) {
        return registered.id == connectionId || registered.connection.expired();
    });
    if (sockets.empty()) {
        connections_.erase(user);
    }
}

std::vector<drogon::WebSocketConnectionPtr> WsHub::collectRecipientConnections(
    std::span<const UserId> memberIds, ConnectionId excludedConnection)
{
    std::vector<drogon::WebSocketConnectionPtr> result;
    const std::lock_guard lock(mutex_);
    for (const auto userId : memberIds) {
        const auto user = connections_.find(userId);
        if (user == connections_.end()) {
            continue;
        }

        auto& sockets = user->second;
        std::erase_if(sockets, [&](const Registration& registered) {
            auto connection = registered.connection.lock();
            if (!connection) {
                return true;
            }
            if (registered.id != excludedConnection) {
                result.push_back(std::move(connection));
            }
            return false;
        });
        if (sockets.empty()) {
            connections_.erase(user);
        }
    }
    return result;
}

} // конец Coo
