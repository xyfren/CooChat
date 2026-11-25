#pragma once

#include "common/Error.hpp"
#include "common/presentation/dtos/ErrorDto.hpp"

#include <glaze/core/common.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace Coo {

struct WsResponse {
    std::string_view type = "response";
    std::string id;
    std::optional<glz::raw_json> success;
    std::optional<Common::ErrorDto> error;

    static WsResponse fail(std::string_view requestId, Common::Error code, std::string_view acceptLanguage)
    {
        const auto message = Common::describeError(code, acceptLanguage);
        return {
            .id = std::string(requestId),
            .success = std::nullopt,
            .error = Common::ErrorDto{.message = message.text, .type = message.type},
        };
    }
};

} // конец Coo
