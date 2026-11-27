#include "ChatWsGateway.hpp"

#include "WsConnectionContext.hpp"
#include "WsMessage.hpp"
#include "WsResponse.hpp"

#include <glaze/json/write.hpp>
#include <trantor/utils/Logger.h>

#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace Coo {
namespace {

void sendResponse(drogon::WebSocketConnection& connection, const WsResponse& response)
{
    if (!connection.connected()) {
        return;
    }

    const auto json = glz::write_json(response);
    if (!json) {
        LOG_ERROR << "Не получилось сериализовать ответ WebSocket";
        connection.shutdown(drogon::CloseCode::kUnexpectedCondition);
        return;
    }
    connection.send(*json);
}

} // конец безымянного пространства имён

ChatWsGateway::ChatWsGateway(WsMessageRouter router, WsHub& hub) : router_(std::move(router)), hub_(hub)
{
}

drogon::Task<> ChatWsGateway::handleNewConnectionCoro(const drogon::HttpRequestPtr& request,
                                                      const drogon::WebSocketConnectionPtr& connection) try
{
    if (!connection->connected()) {
        co_return;
    }

    const auto& session = Common::AuthFilter::session(*request);
    const auto connectionId = WsHandshakeFilter::registrationId(*request);
    if (!session || connectionId == 0) {
        connection->forceClose();
        co_return;
    }
    auto context = std::make_shared<WsConnectionContext>(WsConnectionContext{
        .userId = session->userId,
        .connectionId = connectionId,
        .acceptLanguage = request->getHeader("Accept-Language"),
    });
    connection->setContext(std::move(context));
    if (!hub_.activateSession(session->userId, session->hash, connectionId, session->expiresAt, connection)) {
        connection->forceClose();
    }
} catch (...) {
    LOG_ERROR << "Не получилось зарегистрировать подключение WebSocket";
    connection->shutdown(drogon::CloseCode::kUnexpectedCondition);
}

drogon::Task<> ChatWsGateway::handleConnectionClosedCoro(const drogon::WebSocketConnectionPtr& connection)
{
    if (const auto context = connection->getContext<WsConnectionContext>()) {
        hub_.remove(context->userId, context->connectionId);
    }
    co_return;
}

drogon::Task<> ChatWsGateway::handleNewMessageCoro(const drogon::WebSocketConnectionPtr& connection,
                                                   std::string&& message,
                                                   const drogon::WebSocketMessageType& type) try
{
    if (type != drogon::WebSocketMessageType::Text) {
        co_return;
    }

    const auto context = connection->getContext<WsConnectionContext>();
    if (!context) {
        connection->shutdown(drogon::CloseCode::kViolation);
        co_return;
    }
    if (!hub_.hasConnection(context->userId, context->connectionId)) {
        co_return;
    }

    const auto parsed = parseWsMessage(message);
    if (!parsed) {
        const auto error = Common::describeError(parsed.error(), context->acceptLanguage);
        connection->shutdown(drogon::CloseCode::kWrongMessageContent, std::string(error.type));
        co_return;
    }

    std::optional<WsResponse> response;
    try {
        response = co_await router_.dispatch(*parsed, *context);
    } catch (...) {
        if (!parsed->id) {
            throw;
        }
        LOG_ERROR << "Не получилось обработать запрос WebSocket " << *parsed->id;
        response = WsResponse::fail(*parsed->id, Common::Error::InternalServerError, context->acceptLanguage);
    }

    if (response && hub_.hasConnection(context->userId, context->connectionId)) {
        sendResponse(*connection, *response);
    }
} catch (...) {
    LOG_ERROR << "Не получилось обработать сообщение WebSocket";
    connection->shutdown(drogon::CloseCode::kUnexpectedCondition);
}

} // конец Coo
