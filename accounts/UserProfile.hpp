#pragma once

#include "common/UserId.hpp"

#include <string>

namespace Coo {

struct UserProfile {
    UserId id{}; // 0 - профиль не найден
    std::string username;
    std::string avatarUrl;
};

} // конец Coo
