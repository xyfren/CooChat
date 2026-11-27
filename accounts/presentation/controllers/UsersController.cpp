#include "UsersController.hpp"

#include "accounts/application/dtos/UsersResponseDto.hpp"
#include "accounts/application/usecases/GetCurrentUserUseCase.hpp"
#include "accounts/application/usecases/SearchUsersUseCase.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/utils/HttpResponseBuilder.hpp"

#include <glaze/util/parse.hpp>

#include <utility>

namespace Coo {

drogon::Task<drogon::HttpResponsePtr> UsersController::search(drogon::HttpRequestPtr request)
{
    const auto& query = request->getParameter("q");
    const auto& parameters = request->parameters();
    const auto limit = parameters.contains("limit")
        ? request->getOptionalParameter<std::int64_t>("limit") : 20;
    const auto offset = parameters.contains("offset")
        ? request->getOptionalParameter<std::int64_t>("offset") : 0;
    if (query.size() < 3 || query.size() > 31 || query.find('\0') != std::string::npos ||
        !glz::validate_utf8(query.data(), query.size()) || !limit || *limit < 1 || *limit > 50 ||
        !offset || *offset < 0) {
        co_return Common::httpErrorResponse(*request, Common::Error::InvalidParam);
    }

    const auto& session = *Common::AuthFilter::session(*request);
    auto users = co_await searchUsers_(session.userId, query, static_cast<std::uint32_t>(*limit), *offset);
    UserSearchResponseDto dto;
    dto.success.users.reserve(users.size());
    for (auto& user : users) {
        dto.success.users.push_back({std::to_string(user.id), std::move(user.username), std::move(user.avatarUrl)});
    }
    co_return Common::jsonResponse(drogon::k200OK, dto);
}

drogon::Task<drogon::HttpResponsePtr> UsersController::getCurrentUser(drogon::HttpRequestPtr request)
{
    auto user = co_await getCurrentUser_(Common::AuthFilter::session(*request)->userId);
    if (!user) {
        co_return Common::httpErrorResponse(*request, user.error());
    }

    CurrentUserResponseDto dto{{std::to_string(user->id), std::move(user->username), std::move(user->avatarUrl)}};
    co_return Common::jsonResponse(drogon::k200OK, dto);
}

} // конец Coo
