#pragma once

#include "common/Error.hpp"
#include "common/UserId.hpp"

#include <expected>
#include <string_view>

namespace Coo {

class IAccountsFacade {
public:
    virtual ~IAccountsFacade() = default;

    [[nodiscard]] virtual std::expected<UserId, Common::Error> verifySession(
        std::string_view token) const = 0;
};

} // конец Coo
