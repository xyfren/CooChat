#pragma once

#include "../WsConnectionContext.hpp"
#include "../WsResponse.hpp"
#include "../dtos/SendMessageRequestDto.hpp"

#include <drogon/utils/coroutine.h>

#include <string_view>

namespace Coo {

drogon::Task<WsResponse> handleSendMessage(const WsConnectionContext& context, std::string_view requestId,
                                          SendMessageRequestDto payload);

} // конец Coo
