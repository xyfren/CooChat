#pragma once

#include "chat/application/ports/IRealtimeGateway.hpp"

#include <string>

namespace Coo {

struct WsConnectionContext {
    UserId userId;
    ConnectionId connectionId;
    std::string acceptLanguage;
};

} // конец Coo
