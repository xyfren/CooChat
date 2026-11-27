#pragma once

#include "accounts/application/ports/repositories/ISessionRepository.hpp"
#include "chat/application/ports/IRealtimeGateway.hpp"
#include "common/AuthenticatedSession.hpp"
#include "common/adapters/ITransactionManager.hpp"

namespace Coo {

class LogoutUseCase {
public:
    LogoutUseCase(Common::ITransactionManager& transactions, const ISessionRepository& sessions, IRealtimeGateway& realtimeGateway)
        : transactions_(transactions), sessions_(sessions), realtimeGateway_(realtimeGateway)
    {
    }

    drogon::Task<> operator()(const AuthenticatedSession& session) const
    {
        auto transaction = co_await transactions_.begin();
        co_await sessions_.deleteSession(*transaction, session.hash);
        co_await transaction->commit();
        realtimeGateway_.closeSession(session.userId, session.hash);
    }

private:
    Common::ITransactionManager& transactions_;
    const ISessionRepository& sessions_;
    IRealtimeGateway& realtimeGateway_;
};

} // конец Coo
