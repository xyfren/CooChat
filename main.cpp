#include "accounts/application/AccountsFacade.hpp"
#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/usecases/LoginUseCase.hpp"
#include "accounts/application/usecases/LogoutUseCase.hpp"
#include "accounts/application/usecases/RegisterUserUseCase.hpp"
#include "accounts/database/repository/CredentialsRepository.hpp"
#include "accounts/database/repository/SessionRepository.hpp"
#include "accounts/database/repository/UsersRepository.hpp"
#include "accounts/presentation/controllers/AuthController.hpp"
#include "common/database/PostgresDatabase.hpp"
#include "common/database/transaction/PqTransactionManager.hpp"
#include "common/presentation/controllers/HealthController.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"
#include "common/presentation/middlewares/SessionAuthFilter.hpp"

#include <drogon/HttpAppFramework.h>
#include <pqxx/except>
#include <trantor/utils/ConcurrentTaskQueue.h>
#include <trantor/utils/Logger.h>

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>
#include <string_view>

namespace Coo {

static int run() try
{
    constexpr auto listenAddress = "127.0.0.1";
    constexpr std::uint16_t listenPort = 8080;

    const auto* databaseUrl = std::getenv("COOCHAT_DATABASE_URL");
    if (!databaseUrl || std::string_view(databaseUrl).find_first_not_of(" \t\r\n\f\v") == std::string_view::npos) {
        LOG_ERROR << "Укажи настройки подключения к PostgreSQL в COOCHAT_DATABASE_URL";
        return EXIT_FAILURE;
    }

    PostgresDatabase database(databaseUrl, 2);
    PqTransactionManager txManager(database);
    const UsersRepository usersRepository;
    const CredentialsRepository credentials;
    const SessionRepository sessions;
    const AuthService authService(txManager, usersRepository, sessions);
    const RegisterUserUseCase registerUser(txManager, usersRepository, credentials, authService);
    const LoginUseCase login(txManager, usersRepository, credentials, authService);
    const LogoutUseCase logout(txManager, sessions, authService);
    const AccountsFacade accountsFacade(authService);
    trantor::ConcurrentTaskQueue authWorkers(2, "auth");

    auto& app = drogon::app();
    auto requestFilter = std::make_shared<Common::RequestFilter>(
        app.getLoop(), Common::RequestFilter::RouteLimits{
            {AuthController::registerPath, 3},
            {AuthController::loginPath, 10},
        });
    auto sessionAuthFilter = std::make_shared<Common::SessionAuthFilter>(
        authWorkers, accountsFacade);
    auto authController = std::make_shared<AuthController>(
        registerUser, login, logout, authWorkers);

    app.registerFilter(requestFilter);
    app.registerFilter(sessionAuthFilter);
    app.registerController(authController);

    registerHealthEndpoint(app);
    app.addListener(listenAddress, listenPort);
    app.registerBeginningAdvice([&app, listenAddress, listenPort] {
        const std::string baseUrl = std::string("http://") + listenAddress + ":" + std::to_string(listenPort);
        LOG_INFO << "CooChat слушает " << baseUrl
                 << " (потоков ввода-вывода — " << app.getThreadNum() << ')';
        LOG_INFO << "Проверить, жив ли сервер, можно на " << baseUrl << healthPath;
    });
    app.run();
    authWorkers.stop();
    return EXIT_SUCCESS;
} catch (const pqxx::broken_connection&) {
    LOG_ERROR << "Не получилось подключиться к PostgreSQL, проверь COOCHAT_DATABASE_URL";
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
