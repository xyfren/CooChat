#include "Error.hpp"

#include "Consts.hpp"

#include <string>

namespace Coo::Common {

struct ErrorTranslation {
    std::string_view type;
    std::string_view en;
    std::string_view ru;
};

static ErrorTranslation errorTranslation(Error error)
{
    using enum Error;
    switch (error) {
        case InvalidUsernameLength:
            return {"INVALID_LOGIN_LENGTH", "Username must contain 5 to 31 characters",
                    "Имя пользователя должно содержать от 5 до 31 символа"};
        case InvalidUsernameCharacters:
            return {"INVALID_LOGIN_CHARACTERS", "Invalid username characters",
                    "Недопустимые символы в имени пользователя"};
        case InvalidDisplayName:
            return {"INVALID_DISPLAY_NAME", "Invalid display name", "Недопустимое имя профиля"};
        case InvalidPasswordLength:
            return {"INVALID_PASSWORD_LENGTH", "Password must contain 10 to 127 characters",
                    "Пароль должен содержать от 10 до 127 символов"};
        case InvalidPasswordCharacters:
            return {"INVALID_PASSWORD_CHARACTERS", "Invalid password characters", "Недопустимые символы в пароле"};
        case PasswordOnlyDigits:
            return {"PASSWORD_ONLY_DIGITS", "Password must contain a non-digit character",
                    "Пароль не должен состоять только из цифр"};
        case AccountExists:
            return {"USER_ALREADY_EXISTS", "User already exists", "Пользователь уже существует"};
        case InvalidCredentials:
            return {"INVALID_CREDENTIALS", "Invalid login or password", "Неверный логин или пароль"};
        case InvalidSession:
            return {"INVALID_SESSION", "Invalid session", "Недействительная сессия"};
        case InvalidJson:
            return {"INVALID_JSON_FORMAT", "Invalid JSON", "Некорректный JSON"};
        case MissingRequiredFields:
            return {"MISSING_REQUIRED_FIELDS", "Missing required fields", "Отсутствуют обязательные поля"};
        case InvalidFieldType:
            return {"INVALID_FIELD_TYPE", "Invalid field type", "Недопустимый тип поля"};
        case InvalidFieldValue:
            return {"INVALID_FIELD_VALUE", "Invalid field value", "Недопустимое значение поля"};
        case InvalidParam:
            return {"INVALID_PARAM", "Invalid request parameter", "Некорректный параметр запроса"};
        case InvalidRequestId:
            return {"INVALID_REQUEST_ID", "Missing or invalid X-Request-ID", "Отсутствует или некорректен X-Request-ID"};
        case InvalidWsRequestId:
            return {"INVALID_REQUEST_ID", "Invalid request ID", "Некорректный ID запроса"};
        case UnknownRequestType:
            return {"UNKNOWN_REQUEST_TYPE", "Unknown request type", "Неизвестная команда"};
        case MessageTypeNotAllowed:
            return {"MESSAGE_TYPE_NOT_ALLOWED", "Message type is not allowed", "Этот тип сообщения не поддерживается"};
        case NotImplemented:
            return {"NOT_IMPLEMENTED", "Operation is not implemented", "Операция пока не реализована"};
        case RequestTooLarge:
            return {"REQUEST_TOO_LARGE", "Request body is too large", "Тело запроса слишком большое"};
        case RateLimited:
            return {"RATE_LIMITED", "Too many requests", "Слишком много запросов"};
        case AuthBusy:
            return {"SERVICE_UNAVAILABLE", "Authentication is busy", "Сервис авторизации перегружен"};
        case AnalyzerUnavailable:
            return {"ANALYZER_UNAVAILABLE", "Message analyzer is unavailable", "Сервис анализа сообщений недоступен"};
        case UserNotFound:
            return {"USER_NOT_FOUND", "User not found", "Пользователь не найден"};
        case ResourceNotFound:
            return {"RESOURSE_NOT_FOUND", "Resource not found", "Ресурс не найден"};
        case TextMessageSizeLimitExceeded: {
            static const auto limit = std::to_string(Consts::maxTextMessageSizeBytes);
            static const auto en = "Text message must not exceed " + limit + " UTF-8 bytes";
            static const auto ru = "Текст сообщения не должен превышать " + limit + " байт UTF-8";
            return {"TEXT_MESSAGE_SIZE_LIMIT_EXCEEDED", en, ru};
        }
        case InternalServerError:
            break;
    }
    return {"INTERNAL_SERVER_ERROR", "Internal server error", "Внутренняя ошибка сервера"};
}

ErrorMessage describeError(Error error, std::string_view acceptLanguage)
{
    const auto translation = errorTranslation(error);
    const auto language = acceptLanguage.substr(0, acceptLanguage.find_first_of("-,; \t"));
    if (language == "ru" || language == "RU" || language == "Ru" || language == "rU") {
        return {translation.type, translation.ru};
    }
    return {translation.type, translation.en};
}

} // конец Coo::Common
