#include "GetUserChatsUseCase.hpp"

#include <utility>

namespace Coo {

drogon::Task<std::vector<ChatListItem>> GetUserChatsUseCase::operator()(
    UserId userId, std::uint32_t limit, std::int64_t offset) const
{
    auto transaction = co_await transactions_.begin(Common::TransactionMode::ReadOnly);
    auto chats = co_await chats_.findUserChats(*transaction, userId, limit, offset);
    std::vector<UserId> peerIds;
    peerIds.reserve(chats.size());
    for (const auto& chat : chats) {
        if (chat.peerId) {
            peerIds.push_back(*chat.peerId);
        }
    }

    auto profiles = co_await accounts_.findProfiles(*transaction, peerIds);
    auto profile = profiles.begin();
    for (auto& chat : chats) {
        if (chat.peerId) {
            chat.name = profile->id == 0 ? "Недоступный профиль" : std::move(profile->username);
            chat.avatarUrl = std::move(profile->avatarUrl);
            ++profile;
        }
    }
    co_await transaction->commit();
    co_return chats;
}

} // конец Coo
