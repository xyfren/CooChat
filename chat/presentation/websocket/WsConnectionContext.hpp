#pragma once

#include "common/UserId.hpp"

#include <string>

namespace Coo {

struct WsConnectionContext {
    UserId userId;
    std::string acceptLanguage;
};

} // конец Coo
