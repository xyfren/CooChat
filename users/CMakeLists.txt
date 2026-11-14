add_library(coochat_users STATIC
    application/Users.cpp
    database/repository/UsersRepository.cpp
)
target_include_directories(coochat_users PUBLIC "${PROJECT_SOURCE_DIR}")
target_link_libraries(coochat_users PUBLIC Common PRIVATE coochat_postgresql)
