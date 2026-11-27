#pragma once

#include "UserId.hpp"
#include "SessionHash.hpp"

namespace Coo {

struct AuthenticatedSession {
    UserId userId;
    SessionHash hash;
};

} // конец Coo
