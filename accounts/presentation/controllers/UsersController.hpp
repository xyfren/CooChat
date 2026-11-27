#pragma once

#include "common/presentation/middlewares/AuthFilter.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"

#include <drogon/HttpController.h>

namespace Coo {

class SearchUsersUseCase;

class UsersController final : public drogon::HttpController<UsersController, false> {
public:
    explicit UsersController(const SearchUsersUseCase& searchUsers) : searchUsers_(searchUsers)
    {
    }

    METHOD_LIST_BEGIN
        ADD_METHOD_TO(UsersController::search, "/api/v1/users/search", drogon::Get, drogon::Options,
                      Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> search(drogon::HttpRequestPtr request);

private:
    const SearchUsersUseCase& searchUsers_;
};

} // конец Coo
