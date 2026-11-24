#pragma once

#include <string_view>

namespace Coo::Common {

struct ErrorDto {
    std::string_view message;
    std::string_view type;
};

} // конец Coo::Common
