#pragma once

#include "users/domain/models/UserId.hpp"

#include <string>

namespace Coo {

struct Credentials {
    UserId userId;
    std::string passwordHash;
};

} // namespace Coo
