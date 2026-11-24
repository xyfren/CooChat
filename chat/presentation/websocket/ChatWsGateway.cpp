#include "ChatWsGateway.hpp"

#include "WsMessage.hpp"
#include "common/presentation/dtos/ErrorDto.hpp"

#include <glaze/json/write.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace Coo {
namespace {

struct ConnectionContext {
    UserId userId;
    std::string acceptLanguage;
};

struct WsResponseDto {
    std::string_view type = "response";
    std::string_view id;
    std::optional<glz::raw_json> success;
    std::optional<Common::ErrorDto> error;
};

void sendResponse(drogon::WebSocketConnection& connection, std::string_view id,
                  std::string_view acceptLanguage, WsMessageRouter::Result result)
{
    WsResponseDto response{.id = id};
    if (result) {
        response.success = std::move(*result);
    } else {
        const auto error = Common::describeError(result.error(), acceptLanguage);
        response.error = Common::ErrorDto{.message = error.text, .type = error.type};
    }

    const auto json = glz::write_json(response);
    if (!json) {
        connection.shutdown(drogon::CloseCode::kUnexpectedCondition);
        return;
    }
    connection.send(*json);
}

} // конец безымянного пространства имён

ChatWsGateway::ChatWsGateway(WsMessageRouter router) : router_(std::move(router))
{
}

void ChatWsGateway::handleNewConnection(const drogon::HttpRequestPtr& request,
                                        const drogon::WebSocketConnectionPtr& connection)
{
    if (!connection->connected()) {
        return;
    }

    const auto& session = Common::AuthFilter::session(*request);
    if (!session) {
        connection->shutdown(drogon::CloseCode::kViolation);
        return;
    }

    connection->setContext(std::make_shared<ConnectionContext>(
        session->userId, request->getHeader("Accept-Language")));
    hub_.add(session->userId, connection);
}

void ChatWsGateway::handleConnectionClosed(const drogon::WebSocketConnectionPtr& connection)
{
    if (const auto context = connection->getContext<ConnectionContext>()) {
        hub_.remove(context->userId, connection);
    }
}

void ChatWsGateway::handleNewMessage(const drogon::WebSocketConnectionPtr& connection, std::string&& message,
                                     const drogon::WebSocketMessageType& type)
{
    if (type != drogon::WebSocketMessageType::Text) { // Проверяем что это текстовое WebSocket сообщение
        return;
    }

    const auto context = connection->getContext<ConnectionContext>();
    if (!context) {
        connection->shutdown(drogon::CloseCode::kViolation);
        return;
    }

    const auto parsed = parseWsMessage(message); // Делаем парсинг верхнего уровня json
    if (!parsed) {
        const auto error = Common::describeError(parsed.error(), context->acceptLanguage);
        connection->shutdown(drogon::CloseCode::kWrongMessageContent, std::string(error.type));
        return;
    }

    if (parsed->type == WsMessage::Type::Event) {
        router_.dispatch(*parsed, context->userId, [](WsMessageRouter::Result) {});
        return;
    }

    router_.dispatch(*parsed, context->userId,
        [socket = std::weak_ptr(connection), id = *parsed->id, context](WsMessageRouter::Result result) {
            if (const auto active = socket.lock(); active && active->connected()) {
                sendResponse(*active, id, context->acceptLanguage, std::move(result));
            }
        });
}

} // конец Coo
