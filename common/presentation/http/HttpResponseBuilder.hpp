#pragma once

#include <drogon/HttpResponse.h>
#include <glaze/glaze.hpp>

#include <utility>

namespace Coo::Common {

struct HttpJsonOptions : glz::opts {
    bool escape_control_characters = true;
};

inline drogon::HttpResponsePtr httpResponse(drogon::HttpStatusCode status)
{
    auto response = drogon::HttpResponse::newHttpResponse();
    response->setStatusCode(status);
    response->addHeader("Cache-Control", "no-store");
    response->addHeader("Access-Control-Allow-Origin", "*");
    return response;
}

inline drogon::HttpResponsePtr jsonResponse(drogon::HttpStatusCode status, const auto& value)
{
    auto json = glz::write<HttpJsonOptions{}>(value);
    if (!json) {
        return httpResponse(drogon::k500InternalServerError);
    }

    auto response = httpResponse(status);
    response->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    response->setBody(std::move(*json));
    return response;
}

} // конец Coo::Common
