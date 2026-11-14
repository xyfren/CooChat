add_library(coochat_auth STATIC
    database/repository/CredentialsRepository.cpp
    database/repository/SessionRepository.cpp
)
target_include_directories(coochat_auth PUBLIC "${PROJECT_SOURCE_DIR}")
target_link_libraries(coochat_auth PUBLIC
    Common coochat_users glaze::glaze libsodium::libsodium
    PRIVATE coochat_postgresql)
