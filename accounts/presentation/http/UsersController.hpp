#pragma once

#include "common/presentation/http/middleware/AuthFilter.hpp"
#include "common/presentation/http/middleware/RequestFilter.hpp"

#include <drogon/HttpController.h>

namespace Coo {

class SearchUsersUseCase;
class GetCurrentUserUseCase;

class UsersController final : public drogon::HttpController<UsersController, false> {
public:
    UsersController(const SearchUsersUseCase& searchUsers, const GetCurrentUserUseCase& getCurrentUser)
        : searchUsers_(searchUsers), getCurrentUser_(getCurrentUser)
    {
    }

    METHOD_LIST_BEGIN
        ADD_METHOD_TO(UsersController::search, "/api/v1/users/search", drogon::Get, drogon::Options,
                      Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
        ADD_METHOD_TO(UsersController::getCurrentUser, "/api/v1/users/me", drogon::Get, drogon::Options,
                      Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> search(drogon::HttpRequestPtr request);
    drogon::Task<drogon::HttpResponsePtr> getCurrentUser(drogon::HttpRequestPtr request);

private:
    const SearchUsersUseCase& searchUsers_;
    const GetCurrentUserUseCase& getCurrentUser_;
};

} // конец Coo
