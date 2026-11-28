#pragma once

#include <drogon/HttpRequest.h>

#include <algorithm>
#include <string>
#include <string_view>

namespace Coo::Common {

inline std::string_view bearerToken(const drogon::HttpRequest& request)
{
    std::string_view header = request.getHeader("Authorization");
    constexpr std::string_view scheme = "bearer";
    if (header.size() <= scheme.size() || header[scheme.size()] != ' ' ||
        !std::ranges::equal(header.substr(0, scheme.size()), scheme, [](char value, char lower) {
            return value == lower || value == lower - ('a' - 'A');
        })) {
        return {};
    }

    header.remove_prefix(scheme.size());
    const auto start = header.find_first_not_of(' ');
    if (start == std::string_view::npos) {
        return {};
    }
    return header.substr(start);
}

inline std::string_view sessionToken(const drogon::HttpRequest& request, std::string_view webOrigin)
{
    if (request.headers().contains("authorization")) {
        return bearerToken(request);
    }

    const auto& origin = request.getHeader("Origin");
    const auto& referer = request.getHeader("Referer");
    const bool sameOrigin = !webOrigin.empty() && webOrigin != "null" &&
        (origin.empty() ? referer.starts_with(std::string(webOrigin) + "/") : origin == webOrigin);
    if (sameOrigin) {
        return request.getCookie("coochat_session");
    }
    return {};
}

} // конец Coo::Common
