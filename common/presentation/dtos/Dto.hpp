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

    constexpr explicit DtoJsonOptions(bool rejectUnknownKeys = false)
    {
        null_terminated = false;
        // При true неизвестные ключи вызывают ошибку.
        error_on_unknown_keys = rejectUnknownKeys;
        error_on_missing_keys = true;
    }
};

} // конец detail

template<class Dto, bool RejectUnknownKeys = false>
std::expected<Dto, Common::Error> parseDto(std::string_view body)
{
    Dto dto{};
    const auto error = glz::read<detail::DtoJsonOptions{RejectUnknownKeys}>(dto, body);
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
    if (error == glz::error_code::unknown_key) {
        return std::unexpected(Common::Error::InvalidFieldValue);
    }
    return std::unexpected(Common::Error::InvalidFieldType);
}

} // конец Coo
