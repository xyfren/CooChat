#pragma once

#include "common/presentation/http/middleware/AuthFilter.hpp"
#include "common/presentation/http/middleware/RequestFilter.hpp"

#include <drogon/HttpController.h>
#include <drogon/utils/coroutine.h>

namespace Coo {

class GetUserChatsUseCase;
class GetChatMessagesUseCase;

class ChatController final : public drogon::HttpController<ChatController, false> {
public:
    ChatController(const GetUserChatsUseCase& getUserChats, const GetChatMessagesUseCase& getChatMessages)
        : getUserChats_(getUserChats), getChatMessages_(getChatMessages)
    {
    }

    METHOD_LIST_BEGIN
        ADD_METHOD_TO(ChatController::getUserChats, "/api/v1/chats", drogon::Get, drogon::Options,
                      Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
        ADD_METHOD_TO(ChatController::getChatMessages, "/api/v1/chats/{1}/messages", drogon::Get, drogon::Options,
                      Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> getUserChats(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> getChatMessages(drogon::HttpRequestPtr request, std::string chatId);

private:
    const GetUserChatsUseCase& getUserChats_;
    const GetChatMessagesUseCase& getChatMessages_;
};

} // конец Coo
