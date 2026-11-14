#pragma once

#include "common/Error.hpp"

#include <glaze/glaze.hpp>

#include <expected>
#include <string_view>

namespace Coo {

namespace detail {

struct DtoJsonOptions : glz::opts {
    bool validate_skipped = true;
    bool validate_trailing_whitespace = true;

    constexpr DtoJsonOptions()
    {
        null_terminated = false;
        error_on_unknown_keys = false;
        error_on_missing_keys = true;
    }
};

} // namespace detail

template<class Dto>
[[nodiscard]] std::expected<Dto, Common::Error> parseDto(std::string_view body)
{
    Dto dto{};
    const auto error = glz::read<detail::DtoJsonOptions{}>(dto, body);
    if (!error) {
        return dto;
    }

    glz::skip value;
    if (glz::read<detail::DtoJsonOptions{}>(value, body)) {
        return std::unexpected(Common::Error::InvalidJson);
    }
    if (error == glz::error_code::missing_key) {
        return std::unexpected(Common::Error::MissingRequiredFields);
    }
    return std::unexpected(Common::Error::InvalidFieldType);
}

} // namespace Coo
