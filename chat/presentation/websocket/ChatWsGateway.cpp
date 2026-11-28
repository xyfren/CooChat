#include "ChatWsGateway.hpp"

#include "WsConnectionContext.hpp"
#include "WsMessage.hpp"
#include "WsResponse.hpp"
#include "accounts/IAccountsFacade.hpp"

#include <boost/scope/scope_exit.hpp>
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

ChatWsGateway::ChatWsGateway(WsMessageRouter router, WsHub& hub, const IAccountsFacade& accounts)
    : router_(std::move(router)), hub_(hub), accounts_(accounts)
{
}

drogon::Task<> ChatWsGateway::handleNewConnectionCoro(const drogon::HttpRequestPtr& request,
                                                      const drogon::WebSocketConnectionPtr& connection) try
{
    if (!connection->connected()) {
        co_return;
    }

    const auto& session = Common::AuthFilter::session(*request);
    if (!session) {
        connection->forceClose();
        co_return;
    }
    auto context = std::make_shared<WsConnectionContext>(WsConnectionContext{
        .userId = session->userId,
        .connectionId = 0,
        .acceptLanguage = request->getHeader("Accept-Language"),
    });
    // pending должен быть виден Logout до начала повторной проверки сессии
    auto connectionId = hub_.addPending(session->userId, session->hash, session->expiresAt, connection);
    auto cleanup = boost::scope::scope_exit([&] { hub_.remove(session->userId, connectionId); });
    context->connectionId = connectionId;
    connection->setContext(std::move(context));

    auto verified = co_await accounts_.verifySession(session->hash);
    if (!verified || verified->userId != session->userId || !connection->connected() ||
        !hub_.admit(session->userId, connectionId, verified->expiresAt)) {
        connection->forceClose();
        co_return;
    }
    connection->send(R"({"type":"event","action":"READY","payload":{}})");
    cleanup.set_active(false);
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
    if (!hub_.isActive(context->userId, context->connectionId)) {
        hub_.remove(context->userId, context->connectionId);
        connection->shutdown(drogon::CloseCode::kViolation);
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

    if (response && hub_.isActive(context->userId, context->connectionId)) {
        sendResponse(*connection, *response);
    }
} catch (...) {
    LOG_ERROR << "Не получилось обработать сообщение WebSocket";
    connection->shutdown(drogon::CloseCode::kUnexpectedCondition);
}

} // конец Coo
