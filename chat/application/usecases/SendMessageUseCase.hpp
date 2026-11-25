#pragma once

#include "accounts/IAccountsFacade.hpp"
#include "chat/application/dtos/SendMessageDtos.hpp"
#include "chat/application/ports/IRealtimeGateway.hpp"
#include "chat/application/ports/repositories/IChatRepository.hpp"
#include "chat/application/ports/repositories/IMessageRepository.hpp"
#include "common/Error.hpp"
#include "common/adapters/ITransactionManager.hpp"

#include <expected>
#include <optional>

namespace Coo {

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
