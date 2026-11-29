add_library(coochat_analizer STATIC
    application/usecases/AnalyzeMessageUseCase.cpp
    infrastructure/PresidioAnalyzer.cpp
)
target_include_directories(coochat_analizer PUBLIC "${PROJECT_SOURCE_DIR}")
target_link_libraries(coochat_analizer PUBLIC Common Drogon::Drogon PRIVATE glaze::glaze)
