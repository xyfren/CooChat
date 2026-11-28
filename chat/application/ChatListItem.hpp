#pragma once

#include "chat/domain/models/Chat.hpp"
#include "common/UserId.hpp"

#include <optional>
#include <string>

namespace Coo {

struct ChatListItem {
    ChatId id;
    Chat::Type type;
    std::string name;
    std::string avatarUrl;
    std::optional<UserId> peerId;
};

} // конец Coo
