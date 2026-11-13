#pragma once

#include <drogon/HttpAppFramework.h>

inline constexpr char healthPath[] = "/healthz";

void registerHealthEndpoint(drogon::HttpAppFramework& app);
