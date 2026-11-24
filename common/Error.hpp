#pragma once

#include <string_view>

namespace Coo::Common {

enum class Error {
    InvalidUsernameLength,
    InvalidUsernameCharacters,
    InvalidDisplayName,
    InvalidPasswordLength,
    InvalidPasswordCharacters,
    PasswordOnlyDigits,
    AccountExists,
    InvalidCredentials,
    InvalidSession,
    InvalidJson,
    MissingRequiredFields,
    InvalidFieldType,
    InvalidFieldValue,
    InvalidRequestId,
    InvalidWsRequestId,
    UnknownRequestType,
    RequestTooLarge,
    RateLimited,
    AuthBusy,
    InternalServerError,
};

struct ErrorMessage {
    std::string_view type;
    std::string_view text;
};

[[nodiscard]] ErrorMessage describeError(Error error, std::string_view acceptLanguage);

} // конец Coo::Common
