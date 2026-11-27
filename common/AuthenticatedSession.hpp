#pragma once

#include "UserId.hpp"
#include "SessionHash.hpp"
#include "TimePoint.hpp"

namespace Coo {

struct AuthenticatedSession {
    UserId userId;
    SessionHash hash;
    TimePoint expiresAt;
};

} // конец Coo
