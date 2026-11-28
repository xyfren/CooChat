add_library(coochat_accounts STATIC
    application/services/PasswordHasher.cpp
    database/repository/CredentialsRepository.cpp
    database/repository/SessionRepository.cpp
    database/repository/UsersRepository.cpp
)
target_include_directories(coochat_accounts PUBLIC "${PROJECT_SOURCE_DIR}")
target_link_libraries(coochat_accounts PUBLIC
    Common Drogon::Drogon glaze::glaze libsodium::libsodium
    PRIVATE coochat_postgresql Boost::headers)
