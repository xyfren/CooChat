#pragma once

#include "WsHub.hpp"
#include "WsMessageRouter.hpp"
#include "common/presentation/http/middleware/AuthFilter.hpp"
#include "common/presentation/http/middleware/RequestFilter.hpp"

#include <drogon/WebSocketController.h>

namespace Coo {

class IAccountsFacade;

class ChatWsGateway final : public drogon::WebSocketCoroController<ChatWsGateway, false> {
public:
    ChatWsGateway(WsMessageRouter router, WsHub& hub, const IAccountsFacade& accounts);

    WS_CORO_PATH_LIST_BEGIN
        WS_CORO_PATH_ADD("/ws", drogon::Get, Common::RequestFilter::classTypeName(),
                         Common::AuthFilter::classTypeName());
    WS_CORO_PATH_LIST_END

    drogon::Task<> handleNewConnectionCoro(const drogon::HttpRequestPtr& request,
                                          const drogon::WebSocketConnectionPtr& connection) override;
    drogon::Task<> handleConnectionClosedCoro(const drogon::WebSocketConnectionPtr& connection) override;
    drogon::Task<> handleNewMessageCoro(const drogon::WebSocketConnectionPtr& connection, std::string&& message,
                                       const drogon::WebSocketMessageType& type) override;

private:
    WsMessageRouter router_;
    WsHub& hub_;
    IAccountsFacade& accounts_;
};

} // конец Coo
