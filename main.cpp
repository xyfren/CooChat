#include "auth/Auth.hpp"
#include "auth/database/repository/CredentialsRepository.hpp"
#include "auth/database/repository/SessionRepository.hpp"
#include "auth/presentation/controllers/AuthController.hpp"
#include "common/database/PostgresDatabase.hpp"
#include "common/database/transaction/PqTransactionManager.hpp"
#include "common/presentation/controllers/HealthController.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"
#include "common/presentation/middlewares/SessionAuthFilter.hpp"
#include "users/Users.hpp"
#include "users/database/repository/UsersRepository.hpp"

#include <drogon/HttpAppFramework.h>
#include <trantor/utils/ConcurrentTaskQueue.h>
#include <trantor/utils/Logger.h>

#include <cstdint>
#include <cstdlib>
#include <exception>
#include <memory>
#include <optional>
#include <string>

namespace Coo {

static int run()
{
    constexpr auto listenAddress = "127.0.0.1";
    constexpr std::uint16_t listenPort = 8080;

    auto& app = drogon::app();
    app.registerFilter(std::make_shared<Common::RequestFilter>(app.getLoop(), Common::RequestFilter::RouteLimits{
        {"/api/v1/auth/register", 3},
        {"/api/v1/auth/login", 10},
    }));
    const UsersRepository usersRepository;
    const Users users(usersRepository);
    const CredentialsRepository credentials;
    const SessionRepository sessions;
    std::optional<PostgresDatabase> database;
    std::optional<PqTransactionManager> transactions;
    std::optional<trantor::ConcurrentTaskQueue> authWorkers;
    if (const auto* connection = std::getenv("COOCHAT_DATABASE_URL"); connection && *connection) {
        try {
            database.emplace(connection, 2);
            transactions.emplace(*database);
            auto auth = std::make_shared<Auth>(*transactions, users, credentials, sessions);
            authWorkers.emplace(2, "auth");
            app.registerFilter(std::make_shared<Common::SessionAuthFilter>(
                *authWorkers, [auth](std::string_view token) { return auth->verifySession(token); }));
            app.registerController(std::make_shared<AuthController>(auth, *authWorkers));
        } catch (const std::exception&) {
            LOG_ERROR << "Cannot start authentication. Check the PostgreSQL connection settings.";
            return EXIT_FAILURE;
        }
    }
    registerHealthEndpoint(app);
    app.addListener(listenAddress, listenPort);
    app.registerBeginningAdvice([&app, listenAddress, listenPort] {
        const std::string baseUrl = std::string("http://") + listenAddress + ":" +
                                    std::to_string(listenPort);
        LOG_INFO << "CooChat HTTP server at " << baseUrl
                 << " (" << app.getThreadNum() << " I/O threads)";
        LOG_INFO << "Health check at " << baseUrl << healthPath;
    });
    app.run();
    if (authWorkers) {
        authWorkers->stop();
    }
    return EXIT_SUCCESS;
}

} // namespace Coo

int main()
{
    return Coo::run();
}
