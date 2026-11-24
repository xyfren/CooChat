#pragma once

#include <cstdint>

namespace Coo {

using ChatId = std::int64_t;

struct Chat {
    enum class Type {
        Direct,
        Group,
    };

    ChatId id{};
    Type type = Type::Direct;
};

} // конец Coo
