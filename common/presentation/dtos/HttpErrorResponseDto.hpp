#pragma once

#include <string_view>

namespace Coo::Common {

struct HttpErrorDto {
    std::string_view message;
    std::string_view type;
};

struct HttpErrorResponseDto {
    HttpErrorDto error;
};

} // namespace Coo::Common
