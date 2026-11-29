#pragma once

#include "accounts/IAccountsFacade.hpp"
#include "chat/application/ports/IRealtimeGateway.hpp"
#include "chat/application/ports/repositories/IChatRepository.hpp"
#include "chat/application/ports/repositories/IMessageRepository.hpp"
#include "chat/domain/models/Message.hpp"
#include "common/Error.hpp"
#include "common/TimePoint.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <cstdint>
#include <expected>
#include <optional>
#include <string>

namespace Coo {

struct SendMessageInput {
    std::int64_t idempotencyKey{};
    std::optional<ChatId> chatId;
    std::optional<UserId> recipientId;
    std::optional<std::string> type;
    std::optional<std::string> body;
    bool hasSensitiveData = false;
    std::optional<MessageId> replyToMessageId;
    std::optional<MessageId> forwardedFromMessageId;
};

struct SendMessageResult {
    MessageId messageId;
    TimePoint createdAt;
    ChatId chatId;
    Chat::Type chatType;
    bool hasSensitiveData;
};

class SendMessageUseCase {
public:
    SendMessageUseCase(Common::ITransactionManager& transactions, const IChatRepository& chats,
                       const IMessageRepository& messages, const IAccountsFacade& accounts,
                       IRealtimeGateway& realtimeGateway);

    drogon::Task<std::expected<SendMessageResult, Common::Error>> operator()(UserId senderId, const SendMessageInput& input,
                                                               ConnectionId origin) const;

private:
    static std::optional<Common::Error> validateInput(UserId senderId, const SendMessageInput& input);

    drogon::Task<std::expected<Chat, Common::Error>> resolveChat(Common::ITransaction& transaction, UserId senderId,
                                                  const SendMessageInput& input) const;

    Common::ITransactionManager& transactions_;
    const IChatRepository& chats_;
    const IMessageRepository& messages_;
    const IAccountsFacade& accounts_;
    IRealtimeGateway& realtimeGateway_;
};

} // конец Coo
