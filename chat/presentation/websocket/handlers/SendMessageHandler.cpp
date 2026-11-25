#include "SendMessageHandler.hpp"

namespace Coo {

drogon::Task<WsResponse> handleSendMessage(const WsConnectionContext& context, std::string_view requestId,
                                          SendMessageRequestDto)
{
    co_return WsResponse::fail(requestId, Common::Error::NotImplemented, context.acceptLanguage);
}

} // конец Coo
