#pragma once

#include "chat/application/ports/repositories/IChatRepository.hpp"
#include "chat/application/ports/repositories/IMessageRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <expected>

namespace Coo {

class GetChatMessagesUseCase {
public:
    GetChatMessagesUseCase(Common::ITransactionManager& transactions, const IChatRepository& chats,
                           const IMessageRepository& messages)
        : transactions_(transactions), chats_(chats), messages_(messages)
    {
    }

    drogon::Task<std::expected<std::vector<Message>, Common::Error>> operator()(UserId userId, ChatId chatId,
        std::uint32_t limit, std::optional<MessageId> before, std::optional<MessageId> after,
        bool onlySensitiveData) const;

private:
    Common::ITransactionManager& transactions_;
    const IChatRepository& chats_;
    const IMessageRepository& messages_;
};

} // конец Coo
