#include "accounts/application/AccountsFacade.hpp"
#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/usecases/LoginUseCase.hpp"
#include "accounts/application/usecases/LogoutUseCase.hpp"
#include "accounts/application/usecases/GetCurrentUserUseCase.hpp"
#include "accounts/application/usecases/RegisterUserUseCase.hpp"
#include "accounts/application/usecases/SearchUsersUseCase.hpp"
#include "accounts/database/repository/CredentialsRepository.hpp"
#include "accounts/database/repository/SessionRepository.hpp"
#include "accounts/database/repository/UsersRepository.hpp"
#include "accounts/presentation/controllers/AuthController.hpp"
#include "accounts/presentation/controllers/UsersController.hpp"
#include "chat/application/usecases/SendMessageUseCase.hpp"
#include "chat/application/usecases/GetUserChatsUseCase.hpp"
#include "chat/application/usecases/GetChatMessagesUseCase.hpp"
#include "chat/database/repository/ChatRepository.hpp"
#include "chat/database/repository/MessageRepository.hpp"
#include "chat/presentation/controllers/ChatController.hpp"
#include "chat/presentation/websocket/ChatWsGateway.hpp"
#include "chat/presentation/websocket/ChatWsRoutes.hpp"
#include "chat/presentation/websocket/WsRealtimeGateway.hpp"
#include "common/database/PostgresDatabase.hpp"
#include "common/presentation/controllers/HealthController.hpp"
#include "common/presentation/error/HttpErrorResponse.hpp"
#include "common/presentation/middlewares/AuthFilter.hpp"
#include "common/presentation/middlewares/RequestFilter.hpp"

#include <drogon/HttpAppFramework.h>
#include <boost/scope/scope_exit.hpp>
#include <trantor/utils/Logger.h>

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <memory>
#include <string>

namespace Coo {

static auto startWsSessionExpiryTimer(drogon::HttpAppFramework& app, WsHub& hub)
{
    auto* loop = app.getLoop();
    const auto expiryTimer = loop->runEvery(1.0, [&hub] {
        try {
            const auto now = std::chrono::floor<std::chrono::microseconds>(std::chrono::system_clock::now());
            for (const auto& connection : hub.takeExpiredConnections(now)) {
                connection->forceClose();
            }
        } catch (...) {
            LOG_ERROR << "Не получилось закрыть просроченные подключения WebSocket";
        }
    });
    return boost::scope::scope_exit([loop, expiryTimer] {
        loop->invalidateTimer(expiryTimer);
    });
}

static int run() try
{
    constexpr auto listenAddress = "127.0.0.1";
    constexpr std::uint16_t listenPort = 8080;

    auto& app = drogon::app();
    if (std::filesystem::exists("config.json")) {
        app.loadConfigFile("config.json");
    }
    app.setClientMaxWebSocketMessageSize(16 * 1024);
    app.setExceptionHandler([](const std::exception&, const drogon::HttpRequestPtr& request, auto&& respond) {
        LOG_ERROR << "Не получилось обработать HTTP-запрос: " << request->path();
        respond(Common::httpErrorResponse(*request, Common::Error::InternalServerError));
    });

    PostgresDatabase database;
    const UsersRepository usersRepository;
    const CredentialsRepository credentials;
    const SessionRepository sessions;
    const AuthService authService(database, usersRepository, sessions);
    const RegisterUserUseCase registerUser(database, usersRepository, credentials, authService);
    const LoginUseCase login(database, usersRepository, credentials, authService);
    const SearchUsersUseCase searchUsers(database, usersRepository);
    const GetCurrentUserUseCase getCurrentUser(database, usersRepository);
    const AccountsFacade accountsFacade(authService, usersRepository);
    const ChatRepository chats;
    const MessageRepository messages;
    WsHub hub;
    WsRealtimeGateway realtime(hub);
    const LogoutUseCase logout(database, sessions, realtime);
    const SendMessageUseCase sendMessage(database, chats, messages, accountsFacade, realtime);
    const GetUserChatsUseCase getUserChats(database, chats, accountsFacade);
    const GetChatMessagesUseCase getChatMessages(database, chats, messages);

    auto requestFilter = std::make_shared<Common::RequestFilter>(
        app.getLoop(), Common::RequestFilter::RouteLimits{
            {AuthController::registerPath, 3},
            {AuthController::loginPath, 10},
            {"/ws", 30},
        });
    auto authFilter = std::make_shared<Common::AuthFilter>(accountsFacade, app.getCustomConfig()["web_origin"].asString());
    auto wsHandshakeFilter = std::make_shared<WsHandshakeFilter>(hub, app.getCustomConfig()["web_origin"].asString());
    auto authController = std::make_shared<AuthController>(registerUser, login, logout);

    app.registerFilter(requestFilter);
    app.registerFilter(authFilter);
    app.registerFilter(wsHandshakeFilter);
    app.registerController(authController);
    app.registerController(std::make_shared<UsersController>(searchUsers, getCurrentUser));
    app.registerController(std::make_shared<ChatController>(getUserChats, getChatMessages));
    app.registerController(std::make_shared<ChatWsGateway>(makeChatWsRouter(sendMessage), hub));

    registerHealthEndpoint(app);
    app.addListener(listenAddress, listenPort);

    const std::string baseUrl = std::string("http://") + listenAddress + ":" + std::to_string(listenPort);
    LOG_INFO << "Запуск CooChat на " << baseUrl
             << " (потоков ввода-вывода — " << app.getThreadNum() << ')';
    LOG_INFO << "Адрес проверки состояния — " << baseUrl << healthPath;

    const auto stopExpiryTimer = startWsSessionExpiryTimer(app, hub);
    app.run();
    return EXIT_SUCCESS;
} catch (const std::exception&) {
    LOG_ERROR << "Не получилось запустить CooChat";
    return EXIT_FAILURE;
}

} // конец Coo

int main()
{
    return Coo::run();
}
