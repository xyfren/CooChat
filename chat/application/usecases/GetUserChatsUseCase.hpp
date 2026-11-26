#pragma once

#include "accounts/IAccountsFacade.hpp"
#include "chat/application/ports/repositories/IChatRepository.hpp"
#include "common/adapters/ITransactionManager.hpp"

namespace Coo {

class GetUserChatsUseCase {
public:
    GetUserChatsUseCase(Common::ITransactionManager& transactions, const IChatRepository& chats,
                       const IAccountsFacade& accounts)
        : transactions_(transactions), chats_(chats), accounts_(accounts)
    {
    }

    drogon::Task<std::vector<ChatListItem>> operator()(
        UserId userId, std::uint32_t limit, std::int64_t offset) const;

private:
    Common::ITransactionManager& transactions_;
    const IChatRepository& chats_;
    const IAccountsFacade& accounts_;
};

} // конец Coo
