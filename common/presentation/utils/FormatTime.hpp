#pragma once

#include "common/TimePoint.hpp"

#include <chrono>
#include <format>
#include <string>

namespace Coo::Common {

inline std::string formatApiTime(TimePoint time)
{
    return std::format("{:%FT%T}Z", std::chrono::floor<std::chrono::milliseconds>(time));
}

} // конец Coo::Common
