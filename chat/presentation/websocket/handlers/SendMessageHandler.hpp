#pragma once

#include "../WsMessageRouter.hpp"
#include "../dtos/SendMessageRequestDto.hpp"

namespace Coo {

void handleSendMessage(UserId userId, SendMessageRequestDto payload, WsMessageRouter::Reply reply);

} // конец Coo
