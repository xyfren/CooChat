#include "accounts/application/AccountsFacade.hpp"
#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/usecases/LoginUseCase.hpp"
#include "accounts/application/usecases/LogoutUseCase.hpp"
#include "accounts/application/usecases/RegisterUserUseCase.hpp"
#include "accounts/database/repository/CredentialsRepository.hpp"
#include "accounts/database/repository/SessionRepository.hpp"
#include "accounts/database/repository/UsersRepository.hpp"
#include "accounts/presentation/controllers/AuthController.hpp"
#include "chat/presentation/websocket/ChatWsGateway.hpp"
#include "chat/presentation/websocket/ChatWsRoutes.hpp"
#include "common/database/PostgresDatabase.hpp"
#include "common/database/transaction/PqTransactionManager.hpp"
#include "common/presentation/controllers/HealthController.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/middlewares/AuthFilter.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"

#include <drogon/HttpAppFramework.h>
#include <pqxx/except>
#include <trantor/utils/Logger.h>

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>

namespace Coo {

static int run() try
{
    constexpr auto listenAddress = "127.0.0.1";
    constexpr std::uint16_t listenPort = 8080;

    auto& app = drogon::app();
    if (std::filesystem::exists("config.json")) {
        app.loadConfigFile("config.json");
    }
    app.setExceptionHandler([](const std::exception&, const drogon::HttpRequestPtr& request, auto&& respond) {
        LOG_ERROR << "Не получилось обработать HTTP-запрос: " << request->path();
        respond(Common::httpErrorResponse(*request, Common::Error::InternalServerError));
    });

    PostgresDatabase database(app.getCustomConfig()["database_url"].asString(), 2);
    PqTransactionManager txManager(database);
    const UsersRepository usersRepository;
    const CredentialsRepository credentials;
    const SessionRepository sessions;
    const AuthService authService(txManager, usersRepository, sessions);
    const RegisterUserUseCase registerUser(txManager, usersRepository, credentials, authService);
    const LoginUseCase login(txManager, usersRepository, credentials, authService);
    const LogoutUseCase logout(txManager, sessions, authService);
    const AccountsFacade accountsFacade(authService, usersRepository);

    auto requestFilter = std::make_shared<Common::RequestFilter>(
        app.getLoop(), Common::RequestFilter::RouteLimits{
            {AuthController::registerPath, 3},
            {AuthController::loginPath, 10},
        });
    auto authFilter = std::make_shared<Common::AuthFilter>(
        accountsFacade, app.getCustomConfig()["web_origin"].asString());
    auto authController = std::make_shared<AuthController>(registerUser, login, logout);

    app.registerFilter(requestFilter);
    app.registerFilter(authFilter);
    app.registerController(authController);
    app.registerController(std::make_shared<ChatWsGateway>(makeChatWsRouter()));

    registerHealthEndpoint(app);
    app.addListener(listenAddress, listenPort);
    app.registerBeginningAdvice([&app, listenAddress, listenPort] {
        const std::string baseUrl = std::string("http://") + listenAddress + ":" + std::to_string(listenPort);
        LOG_INFO << "CooChat слушает " << baseUrl
                 << " (потоков ввода-вывода — " << app.getThreadNum() << ')';
        LOG_INFO << "Проверка состояния доступна по адресу " << baseUrl << healthPath;
    });
    app.run();
    return EXIT_SUCCESS;
} catch (const pqxx::broken_connection&) {
    LOG_ERROR << "Не получилось подключиться к PostgreSQL";
    return EXIT_FAILURE;
} catch (const std::exception&) {
    LOG_ERROR << "Не получилось запустить CooChat";
    return EXIT_FAILURE;
}

} // конец Coo

int main()
{
    return Coo::run();
}
