#include "HealthController.hpp"
#include "common/presentation/http/dto/HealthResponseDto.hpp"

#include <drogon/HttpResponse.h>
#include <glaze/glaze.hpp>

#include <functional>
#include <utility>

namespace Coo {

static void handleHealthRequest(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& respond)
{
    auto response = drogon::HttpResponse::newHttpResponse();
    auto body = glz::write_json(HealthResponseDto{"ok"});
    if (!body) {
        response->setStatusCode(drogon::k500InternalServerError);
        respond(response);
        return;
    }

    response->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    response->setBody(std::move(*body));
    respond(response);
}

void registerHealthEndpoint(drogon::HttpAppFramework& app)
{
    app.registerHandler(healthPath, &handleHealthRequest, {drogon::Get});
}

} // конец Coo
