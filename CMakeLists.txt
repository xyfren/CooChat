cmake_minimum_required(VERSION 3.24)
project(CooChat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Drogon CONFIG REQUIRED)
find_package(glaze CONFIG REQUIRED)
find_package(libpqxx CONFIG REQUIRED)
find_package(libsodium CONFIG REQUIRED)

add_subdirectory(common)
add_subdirectory(common/database)
add_subdirectory(users)
add_subdirectory(auth)

add_executable(coochat
    main.cpp
    auth/presentation/controllers/AuthController.cpp
    common/presentation/controllers/HealthController.cpp
    common/presentation/error/HttpErrorResponse.cpp
    common/presentation/middlewares/RequestFilter.cpp
    common/presentation/middlewares/SessionAuthFilter.cpp
)

target_link_libraries(coochat PRIVATE
    coochat_auth
    coochat_postgresql
    Drogon::Drogon
    glaze::glaze
)
