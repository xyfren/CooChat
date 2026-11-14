#pragma once

#include <drogon/HttpAppFramework.h>

namespace Coo {

inline constexpr char healthPath[] = "/healthz";

void registerHealthEndpoint(drogon::HttpAppFramework& app);

} // namespace Coo
