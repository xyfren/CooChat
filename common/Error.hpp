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
    InvalidParam,
    InvalidRequestId,
    InvalidWsRequestId,
    UnknownRequestType,
    MessageTypeNotAllowed,
    NotImplemented,
    RequestTooLarge,
    RateLimited,
    AuthBusy,
    AnalyzerUnavailable,
    InternalServerError,
    UserNotFound,
    ResourceNotFound,
    TextMessageSizeLimitExceeded,
};

struct ErrorMessage {
    std::string_view type;
    std::string_view text;
};

ErrorMessage describeError(Error error, std::string_view acceptLanguage);

} // конец Coo::Common
