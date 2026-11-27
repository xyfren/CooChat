cmake_minimum_required(VERSION 3.24)
project(CooChat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Boost CONFIG REQUIRED)
find_package(Drogon CONFIG REQUIRED)
find_package(glaze CONFIG REQUIRED)
find_package(libsodium CONFIG REQUIRED)

add_subdirectory(common)
add_subdirectory(common/database)
add_subdirectory(accounts)

add_executable(coochat
    main.cpp
    accounts/presentation/controllers/AuthController.cpp
    accounts/presentation/controllers/UsersController.cpp
    chat/application/usecases/GetChatMessagesUseCase.cpp
    chat/application/usecases/GetUserChatsUseCase.cpp
    chat/application/usecases/SendMessageUseCase.cpp
    chat/database/repository/ChatRepository.cpp
    chat/database/repository/MessageRepository.cpp
    chat/presentation/controllers/ChatController.cpp
    chat/presentation/websocket/ChatWsGateway.cpp
    chat/presentation/websocket/WsHandshakeFilter.cpp
    chat/presentation/websocket/WsHub.cpp
    chat/presentation/websocket/WsMessage.cpp
    chat/presentation/websocket/WsMessageRouter.cpp
    chat/presentation/websocket/WsRealtimeGateway.cpp
    chat/presentation/websocket/handlers/SendMessageHandler.cpp
    common/presentation/controllers/HealthController.cpp
    common/presentation/error/HttpErrorResponse.cpp
    common/presentation/middlewares/AuthFilter.cpp
    common/presentation/middlewares/RequestFilter.cpp
)

target_link_libraries(coochat PRIVATE
    coochat_accounts
    coochat_postgresql
    Boost::headers
    Drogon::Drogon
    glaze::glaze
)
