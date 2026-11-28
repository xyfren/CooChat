#pragma once

#include <string>
#include <vector>

namespace Coo {

struct ChatListResponseDto {
    struct Chat {
        std::string id;
        std::string name;
        std::string avatarUrl;
        std::string type;
    };

    struct Success {
        std::vector<Chat> chats;
    };

    Success success;
};

} // конец Coo
