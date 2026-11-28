#pragma once

#include <optional>
#include <string>

namespace Coo {

struct RegisterUserInput {
    std::string username;
    std::string password;
    std::optional<std::string> displayName;
};

struct LoginInput {
    std::string username;
    std::string password;
};

} // конец Coo
