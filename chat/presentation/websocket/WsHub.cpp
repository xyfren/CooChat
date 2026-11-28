#include "WsHub.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <utility>

namespace Coo {

ConnectionId WsHub::addPending(UserId userId, const SessionHash& hash, TimePoint expiresAt,
                               const drogon::WebSocketConnectionPtr& connection)
{
    const std::lock_guard lock(mutex_);
    if (nextId_ == 0) {
        throw std::overflow_error("Закончились идентификаторы подключений WebSocket");
    }
    const auto id = nextId_++;
    const auto expiration = expirations_.emplace(expiresAt, std::pair{userId, id});
    try {
        connections_[userId].push_back(Registration{
            .id = id, .connection = connection, .hash = hash, .expiration = expiration,
        });
    } catch (...) {
        expirations_.erase(expiration);
        const auto user = connections_.find(userId);
        if (user != connections_.end() && user->second.empty()) {
            connections_.erase(user);
        }
        throw;
    }
    return id;
}

bool WsHub::admit(UserId userId, ConnectionId connectionId, TimePoint expiresAt)
{
    const std::lock_guard lock(mutex_);
    const auto user = connections_.find(userId);
    if (user == connections_.end() || expiresAt <= std::chrono::system_clock::now()) {
        return false;
    }

    auto& registrations = user->second;
    const auto registration = std::ranges::find(registrations, connectionId, &Registration::id);
    if (registration == registrations.end() || registration->active) {
        return false;
    }
    const auto connection = registration->connection.lock();
    if (!connection || !connection->connected()) {
        return false;
    }

    if (registration->expiration->first != expiresAt) {
        const auto expiration = expirations_.emplace(expiresAt, std::pair{userId, connectionId});
        expirations_.erase(registration->expiration);
        registration->expiration = expiration;
    }
    registration->active = true;
    return true;
}

bool WsHub::isActive(UserId userId, ConnectionId connectionId)
{
    const std::lock_guard lock(mutex_);
    const auto user = connections_.find(userId);
    return user != connections_.end() &&
           std::ranges::any_of(user->second, [connectionId](const Registration& registered) {
               if (registered.id != connectionId || !registered.active ||
                   registered.expiration->first <= std::chrono::system_clock::now()) {
                   return false;
               }
               const auto connection = registered.connection.lock();
               return connection && connection->connected();
           });
}

std::vector<drogon::WebSocketConnectionPtr> WsHub::takeSessionConnections(UserId userId, const SessionHash& hash)
{
    std::vector<drogon::WebSocketConnectionPtr> result;
    const std::lock_guard lock(mutex_);
    const auto user = connections_.find(userId);
    if (user == connections_.end()) {
        return result;
    }
    auto& sockets = user->second;
    result.reserve(sockets.size());
    std::erase_if(sockets, [&](const Registration& registered) {
        if (registered.hash != hash) {
            if (!registered.connection.expired()) {
                return false;
            }
        } else if (auto connection = registered.connection.lock()) {
            result.push_back(std::move(connection));
        }
        expirations_.erase(registered.expiration);
        return true;
    });
    if (sockets.empty()) {
        connections_.erase(user);
    }
    return result;
}

std::vector<drogon::WebSocketConnectionPtr> WsHub::takeExpiredConnections(TimePoint now)
{
    std::vector<drogon::WebSocketConnectionPtr> result;
    const std::lock_guard lock(mutex_);
    while (!expirations_.empty() && expirations_.begin()->first <= now) {
        const auto expiration = expirations_.begin();
        const auto [userId, connectionId] = expiration->second;
        const auto user = connections_.find(userId);
        if (user != connections_.end()) {
            auto& sockets = user->second;
            const auto registered = std::ranges::find(sockets, connectionId, &Registration::id);
            if (registered != sockets.end()) {
                if (auto connection = registered->connection.lock()) {
                    result.push_back(std::move(connection));
                }
                sockets.erase(registered);
            }
            if (sockets.empty()) {
                connections_.erase(user);
            }
        }
        expirations_.erase(expiration);
    }
    return result;
}

void WsHub::remove(UserId userId, ConnectionId connectionId)
{
    const std::lock_guard lock(mutex_);
    const auto user = connections_.find(userId);
    if (user == connections_.end()) {
        return;
    }

    auto& sockets = user->second;
    std::erase_if(sockets, [&](const Registration& registered) {
        if (registered.id != connectionId && !registered.connection.expired()) {
            return false;
        }
        expirations_.erase(registered.expiration);
        return true;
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
    const auto now = std::chrono::system_clock::now();
    for (const auto userId : memberIds) {
        const auto user = connections_.find(userId);
        if (user == connections_.end()) {
            continue;
        }

        auto& sockets = user->second;
        std::erase_if(sockets, [&](const Registration& registered) {
            auto connection = registered.connection.lock();
            if (!connection) {
                expirations_.erase(registered.expiration);
                return true;
            }
            if (registered.active && registered.expiration->first > now &&
                registered.id != excludedConnection && connection->connected()) {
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
