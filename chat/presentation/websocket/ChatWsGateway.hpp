#pragma once

#include "WsHub.hpp"
#include "WsMessageRouter.hpp"
#include "common/presentation/middlewares/AuthFilter.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"

#include <drogon/WebSocketController.h>

namespace Coo {

class ChatWsGateway final : public drogon::WebSocketController<ChatWsGateway, false> {
public:
    explicit ChatWsGateway(WsMessageRouter router);

    WS_PATH_LIST_BEGIN
        WS_PATH_ADD("/ws", drogon::Get, Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
    WS_PATH_LIST_END

    void handleNewConnection(const drogon::HttpRequestPtr& request,
                             const drogon::WebSocketConnectionPtr& connection) override;
    void handleConnectionClosed(const drogon::WebSocketConnectionPtr& connection) override;
    void handleNewMessage(const drogon::WebSocketConnectionPtr& connection, std::string&& message,
                          const drogon::WebSocketMessageType& type) override;

private:
    WsMessageRouter router_;
    WsHub hub_;
};

} // конец Coo
