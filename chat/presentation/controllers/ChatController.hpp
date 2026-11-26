#pragma once

#include "common/presentation/middlewares/AuthFilter.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"

#include <drogon/HttpController.h>
#include <drogon/utils/coroutine.h>

namespace Coo {

class GetUserChatsUseCase;

class ChatController final : public drogon::HttpController<ChatController, false> {
public:
    explicit ChatController(const GetUserChatsUseCase& getUserChats)
        : getUserChats_(getUserChats)
    {
    }

    METHOD_LIST_BEGIN
        ADD_METHOD_TO(ChatController::getUserChats, "/api/v1/chats", drogon::Get, drogon::Options,
                      Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> getUserChats(drogon::HttpRequestPtr request);

private:
    const GetUserChatsUseCase& getUserChats_;
};

} // конец Coo
