#pragma once

#include <optional>
#include <string>

namespace Coo {

struct RegisterRequestDto {
    std::string username;
    std::string password;
    std::optional<std::string> displayName;
};

struct LoginRequestDto {
    std::string username;
    std::string password;
};

struct SessionResponseDto {
    std::string sessionToken;
};

template<class Body>
struct AuthSuccessResponseDto {
    Body success;
};

} // конец Coo
