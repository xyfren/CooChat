#pragma once

#include "common/UserId.hpp"

#include <string>

namespace Coo {

struct Credentials {
    UserId userId;
    std::string passwordHash;
};

} // конец Coo
