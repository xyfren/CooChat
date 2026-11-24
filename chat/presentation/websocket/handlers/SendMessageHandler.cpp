#include "SendMessageHandler.hpp"

namespace Coo {

void handleSendMessage(UserId, SendMessageRequestDto, WsMessageRouter::Reply reply)
{
    reply(std::unexpected(Common::Error::NotImplemented));
}

} // конец Coo
