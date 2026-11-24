#pragma once

#include <chrono>
#include <cstdint>

namespace Coo {

using TimePoint = std::chrono::sys_time<std::chrono::microseconds>;

constexpr TimePoint timePointFromUnixMicroseconds(std::int64_t microseconds) noexcept
{
    return TimePoint{std::chrono::microseconds{microseconds}};
}

} // конец Coo
