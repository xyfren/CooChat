#include "WsHub.hpp"

namespace Coo {

void WsHub::add(UserId userId, const drogon::WebSocketConnectionPtr& connection)
{
    const std::lock_guard lock(mutex_);
    connections_[userId].emplace_back(connection);
}

void WsHub::remove(UserId userId, const drogon::WebSocketConnectionPtr& connection)
{
    const std::lock_guard lock(mutex_);
    const auto user = connections_.find(userId);
    if (user == connections_.end()) {
        return;
    }

    auto& sockets = user->second;
    std::erase_if(sockets, [&connection](const auto& registered) {
        const auto active = registered.lock();
        return !active || active == connection;
    });
    if (sockets.empty()) {
        connections_.erase(user);
    }
}

} // конец Coo
