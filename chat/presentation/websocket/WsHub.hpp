#pragma once

#include "common/UserId.hpp"

#include <drogon/WebSocketConnection.h>

#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace Coo {

class WsHub {
public:
    void add(UserId userId, const drogon::WebSocketConnectionPtr& connection);
    void remove(UserId userId, const drogon::WebSocketConnectionPtr& connection);

private:
    std::mutex mutex_;
    std::unordered_map<UserId, std::vector<std::weak_ptr<drogon::WebSocketConnection>>> connections_;
};

} // конец Coo
