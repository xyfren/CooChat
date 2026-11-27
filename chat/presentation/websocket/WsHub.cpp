#include "WsHub.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace Coo {

ConnectionId WsHub::addCheckingSession(const SessionHash& hash)
{
    const std::lock_guard lock(mutex_);
    if (nextId_ == 0) {
        throw std::overflow_error("Закончились идентификаторы подключений WebSocket");
    }
    const auto id = nextId_++;
    checking_[hash].push_back(Registration{
        .id = id, .connection = {}, .hash = hash, .expiration = expirations_.end(),
    });
    return id;
}

void WsHub::eraseCheckingSession(const SessionHash& hash, ConnectionId connectionId)
{
    const std::lock_guard lock(mutex_);
    const auto session = checking_.find(hash);
    if (session == checking_.end()) {
        return;
    }

    auto& registrations = session->second;
    std::erase_if(registrations, [connectionId](const Registration& registration) {
        return registration.id == connectionId;
    });
    if (registrations.empty()) {
        checking_.erase(session);
    }
}

bool WsHub::activateSession(UserId userId, const SessionHash& hash, ConnectionId connectionId,
                            TimePoint expiresAt, const drogon::WebSocketConnectionPtr& connection)
{
    const std::lock_guard lock(mutex_);
    const auto session = checking_.find(hash);
    if (session == checking_.end()) {
        return false;
    }

    auto& registrations = session->second;
    const auto registration = std::ranges::find(registrations, connectionId, &Registration::id);
    if (registration == registrations.end()) {
        return false;
    }

    registration->connection = connection;
    const auto expiration = expirations_.emplace(expiresAt, std::pair{userId, connectionId});
    registration->expiration = expiration;
    try {
        connections_[userId].push_back(std::move(*registration));
    } catch (...) {
        expirations_.erase(expiration);
        registration->expiration = expirations_.end();
        throw;
    }
    registrations.erase(registration);
    if (registrations.empty()) {
        checking_.erase(session);
    }
    return true;
}

bool WsHub::hasConnection(UserId userId, ConnectionId connectionId)
{
    const std::lock_guard lock(mutex_);
    const auto user = connections_.find(userId);
    return user != connections_.end() &&
           std::ranges::any_of(user->second, [connectionId](const Registration& registered) {
               return registered.id == connectionId;
           });
}

std::vector<drogon::WebSocketConnectionPtr> WsHub::getSessionConnections(UserId userId, const SessionHash& hash)
{
    std::vector<drogon::WebSocketConnectionPtr> result;
    const std::lock_guard lock(mutex_);
    checking_.erase(hash);
    const auto user = connections_.find(userId);
    if (user == connections_.end()) {
        return result;
    }
    auto& sockets = user->second;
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
