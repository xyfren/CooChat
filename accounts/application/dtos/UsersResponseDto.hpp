#pragma once

#include <string>
#include <vector>

namespace Coo {

struct UserProfileDto {
    std::string id;
    std::string username;
    std::string avatarUrl;
};

struct UserSearchResponseDto {
    struct Success {
        std::vector<UserProfileDto> users;
    };

    Success success;
};

} // конец Coo
