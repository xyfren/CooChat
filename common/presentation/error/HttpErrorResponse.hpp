#pragma once

#include "common/Error.hpp"

#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>

namespace Coo::Common {

drogon::HttpResponsePtr httpErrorResponse(const drogon::HttpRequest& request, Error error);

} // namespace Coo::Common
