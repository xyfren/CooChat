#pragma once

#include "../WsConnectionContext.hpp"
#include "../WsResponse.hpp"
#include "../dto/SendMessageDtos.hpp"
#include "chat/application/usecases/SendMessageUseCase.hpp"

#include <drogon/utils/coroutine.h>

#include <string_view>

namespace Coo {

drogon::Task<WsResponse> handleSendMessage(const SendMessageUseCase& sendMessage,
                                          const WsConnectionContext& context, std::string_view requestId,
                                          SendMessageRequestDto payload);

} // конец Coo
