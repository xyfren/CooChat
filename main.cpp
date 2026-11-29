#include "accounts/application/AccountsFacade.hpp"
#include "accounts/application/services/AuthService.hpp"
#include "accounts/application/services/PasswordHasher.hpp"
#include "accounts/application/usecases/LoginUseCase.hpp"
#include "accounts/application/usecases/LogoutUseCase.hpp"
#include "accounts/application/usecases/GetCurrentUserUseCase.hpp"
#include "accounts/application/usecases/RegisterUserUseCase.hpp"
#include "accounts/application/usecases/SearchUsersUseCase.hpp"
#include "accounts/database/repository/CredentialsRepository.hpp"
#include "accounts/database/repository/SessionRepository.hpp"
#include "accounts/database/repository/UsersRepository.hpp"
#include "accounts/presentation/http/AuthController.hpp"
#include "accounts/presentation/http/UsersController.hpp"
#include "chat/application/usecases/SendMessageUseCase.hpp"
#include "chat/application/usecases/GetUserChatsUseCase.hpp"
#include "chat/application/usecases/GetChatMessagesUseCase.hpp"
#include "analizer/application/usecases/AnalyzeMessageUseCase.hpp"
#include "analizer/infrastructure/PresidioAnalyzer.hpp"
#include "analizer/presentation/http/AnalyzerController.hpp"
#include "chat/database/repository/ChatRepository.hpp"
#include "chat/database/repository/MessageRepository.hpp"
#include "chat/presentation/http/ChatController.hpp"
#include "chat/presentation/websocket/ChatWsGateway.hpp"
#include "chat/presentation/websocket/ChatWsRoutes.hpp"
#include "chat/presentation/websocket/WsRealtimeGateway.hpp"
#include "common/database/PostgresDatabase.hpp"
#include "common/presentation/http/HealthController.hpp"
#include "common/presentation/http/HttpErrorResponse.hpp"
#include "common/presentation/http/middleware/AuthFilter.hpp"
#include "common/presentation/http/middleware/RequestFilter.hpp"

#include <drogon/HttpAppFramework.h>
#include <drogon/utils/coroutine.h>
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

static void configureShutdown(drogon::HttpAppFramework& app, PasswordHasher& passwords)
{
    const auto stop = [&app, &passwords] {
        app.getLoop()->queueInLoop(drogon::async_func([&app, &passwords]() -> drogon::Task<> {
            co_await passwords.stop();
            app.quit();
        }));
    };
    app.setTermSignalHandler(stop);
    app.setIntSignalHandler(stop);
}

static int run() try
{
    const char* listenAddress = std::getenv("COOCHAT_LISTEN_ADDRESS");
    if (listenAddress == nullptr || *listenAddress == '\0') {
        listenAddress = "127.0.0.1";
    }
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
    // accounts module
    const UsersRepository usersRepository;
    const CredentialsRepository credentials;
    const SessionRepository sessions;
    PasswordHasher passwords;
    const AuthService authService(database, usersRepository, sessions);
    const RegisterUserUseCase registerUser(database, usersRepository, credentials, authService, passwords);
    const LoginUseCase login(database, usersRepository, credentials, authService, passwords);
    const SearchUsersUseCase searchUsers(database, usersRepository);
    const GetCurrentUserUseCase getCurrentUser(database, usersRepository);
    AccountsFacade accountsFacade(authService, usersRepository);
    // chat module
    const ChatRepository chats;
    const MessageRepository messages;
    WsHub hub;
    WsRealtimeGateway realtime(hub);
    const LogoutUseCase logout(database, sessions, realtime);
    const SendMessageUseCase sendMessage(database, chats, messages, accountsFacade, realtime);
    const GetUserChatsUseCase getUserChats(database, chats, accountsFacade);
    const GetChatMessagesUseCase getChatMessages(database, chats, messages);
    // analizer module
    const PresidioAnalyzer sensitiveDataAnalyzer(app.getCustomConfig()["presidio_url"].asString());
    const AnalyzeMessageUseCase analyzeMessage(sensitiveDataAnalyzer);

    auto requestFilter = std::make_shared<Common::RequestFilter>(
        app.getLoop(), Common::RequestFilter::RouteLimits{
            {AuthController::registerPath, 3},
            {AuthController::loginPath, 10},
            {"/api/v1/messages/analyze", 30},
            {"/ws", 30},
        });
    auto authFilter = std::make_shared<Common::AuthFilter>(accountsFacade, app.getCustomConfig()["web_origin"].asString());
    auto authController = std::make_shared<AuthController>(registerUser, login, logout);

    app.registerFilter(requestFilter);
    app.registerFilter(authFilter);
    app.registerController(authController);
    app.registerController(std::make_shared<UsersController>(searchUsers, getCurrentUser));
    app.registerController(std::make_shared<ChatController>(getUserChats, getChatMessages));
    app.registerController(std::make_shared<AnalyzerController>(analyzeMessage));
    app.registerController(std::make_shared<ChatWsGateway>(makeChatWsRouter(sendMessage), hub, accountsFacade));

    registerHealthEndpoint(app);
    app.addListener(listenAddress, listenPort);

    const std::string baseUrl = std::string("http://") + listenAddress + ":" + std::to_string(listenPort);
    LOG_INFO << "Запуск CooChat на " << baseUrl
             << " (потоков ввода-вывода — " << app.getThreadNum() << ')';
    LOG_INFO << "Адрес проверки состояния — " << baseUrl << healthPath;

    const auto stopExpiryTimer = startWsSessionExpiryTimer(app, hub);
    configureShutdown(app, passwords);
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
