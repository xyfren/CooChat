#include "HealthController.hpp"

#include <drogon/HttpResponse.h>
#include <glaze/glaze.hpp>

#include <functional>
#include <string_view>
#include <utility>

struct HealthResponse {
    std::string_view status;
};

static void handleHealthRequest(
    const drogon::HttpRequestPtr&,
    std::function<void(const drogon::HttpResponsePtr&)>&& respond)
{
    auto response = drogon::HttpResponse::newHttpResponse();
    auto body = glz::write_json(HealthResponse{"ok"});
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
