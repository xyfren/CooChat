#include "WsHandshakeFilter.hpp"

#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/utils/SessionToken.hpp"

#include <memory>
#include <utility>

namespace Coo {
namespace {

const std::string registrationKey = "coochat.wsRegistration";

struct CheckingRegistration {
    CheckingRegistration(WsHub& hub, const SessionHash& hash)
        : hub(hub), hash(hash), id(hub.addCheckingSession(hash))
    {
    }

    ~CheckingRegistration()
    {
        // запрос может завершиться до вызова gateway. Активную запись очищает закрытие сокета
        hub.eraseCheckingSession(hash, id);
    }

    WsHub& hub;
    SessionHash hash;
    ConnectionId id;
};

} // конец безымянного пространства имён

WsHandshakeFilter::WsHandshakeFilter(WsHub& hub, std::string webOrigin)
    : hub_(hub), webOrigin_(std::move(webOrigin))
{
}

void WsHandshakeFilter::doFilter(const drogon::HttpRequestPtr& request, drogon::FilterCallback&& reject,
                                 drogon::FilterChainCallback&& accept)
{
    const auto hash = Common::hashSessionToken(Common::sessionToken(*request, webOrigin_));
    if (!hash) {
        reject(Common::httpErrorResponse(*request, Common::Error::InvalidSession));
        return;
    }

    request->attributes()->insert(registrationKey, std::make_shared<CheckingRegistration>(hub_, *hash));
    accept();
}

ConnectionId WsHandshakeFilter::registrationId(const drogon::HttpRequest& request)
{
    const auto& registration = request.attributes()->get<std::shared_ptr<CheckingRegistration>>(registrationKey);
    return registration ? registration->id : 0;
}

} // конец Coo
