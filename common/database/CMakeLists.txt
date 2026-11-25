add_library(coochat_postgresql STATIC PostgresDatabase.cpp transaction/PostgresTransaction.cpp)
target_include_directories(coochat_postgresql PUBLIC "${PROJECT_SOURCE_DIR}")
target_link_libraries(coochat_postgresql PUBLIC Drogon::Drogon)
