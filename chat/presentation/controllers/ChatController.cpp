#include "ChatController.hpp"

#include "chat/application/usecases/GetUserChatsUseCase.hpp"
#include "chat/presentation/dtos/ChatListResponseDto.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/utils/HttpResponseBuilder.hpp"

#include <charconv>
#include <optional>
#include <string_view>
#include <utility>

namespace Coo {

template<class T>
static std::optional<T> parseInteger(std::string_view text)
{
    T value{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size()) {
        return std::nullopt;
    }
    return value;
}

drogon::Task<drogon::HttpResponsePtr> ChatController::getUserChats(drogon::HttpRequestPtr request)
{
    const auto limitText = request->getOptionalParameter<std::string>("limit");
    const auto offsetText = request->getOptionalParameter<std::string>("offset");
    const auto limit = parseInteger<std::uint32_t>(limitText.value_or("20"));
    const auto offset = parseInteger<std::int64_t>(offsetText.value_or("0"));
    if (!limit || *limit > 100 || !offset || *offset < 0) {
        co_return Common::httpErrorResponse(*request, Common::Error::InvalidParam);
    }

    auto chats = co_await getUserChats_(Common::AuthFilter::session(*request)->userId, *limit, *offset);
    ChatListResponseDto dto;
    dto.success.chats.reserve(chats.size());
    for (auto& chat : chats) {
        dto.success.chats.push_back({
            .id = std::to_string(chat.id),
            .name = std::move(chat.name),
            .avatarUrl = std::move(chat.avatarUrl),
            .type = chat.type == Chat::Type::Direct ? "direct" : "group",
        });
    }
    co_return Common::jsonResponse(drogon::k200OK, dto);
}

} // конец Coo
