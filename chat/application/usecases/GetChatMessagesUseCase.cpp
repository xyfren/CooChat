#include "GetChatMessagesUseCase.hpp"

namespace Coo {

drogon::Task<std::expected<std::vector<Message>, Common::Error>> GetChatMessagesUseCase::operator()(
    UserId userId, ChatId chatId, std::uint32_t limit,
    std::optional<MessageId> before, std::optional<MessageId> after, bool onlySensitiveData) const
{
    auto transaction = co_await transactions_.begin(Common::TransactionMode::ReadOnly);
    if (!(co_await chats_.findForMember(*transaction, chatId, userId))) {
        co_return std::unexpected(Common::Error::ResourceNotFound);
    }
    auto messages = co_await messages_.findMessages(*transaction, chatId, limit, before, after,
        onlySensitiveData ? std::optional{userId} : std::nullopt);
    co_await transaction->commit();
    co_return messages;
}

} // конец Coo
