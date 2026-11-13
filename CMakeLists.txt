cmake_minimum_required(VERSION 3.24)
project(CooChat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Drogon CONFIG REQUIRED)
find_package(glaze CONFIG REQUIRED)
find_package(libpqxx CONFIG REQUIRED)

add_subdirectory(auth)
add_subdirectory(infrastructure/postgresql)

add_executable(coochat
    main.cpp
    api/http/HealthController.cpp
)

target_link_libraries(coochat PRIVATE
    coochat_auth
    coochat_postgresql
    Drogon::Drogon
    glaze::glaze
)
