#pragma once

#include <string>

namespace Coo {

struct SessionResponseDto {
    std::string sessionToken;
};

template<class Body>
struct AuthSuccessResponseDto {
    Body success;
};

} // namespace Coo
