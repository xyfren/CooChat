#pragma once

#include "analizer/application/usecases/AnalyzeMessageUseCase.hpp"

namespace Coo {

struct AnalyzeMessageRequestDto {
    std::string body;
};

struct AnalyzeMessageResponseDto {
    struct Success {
        std::string_view offsetUnit = "unicodeCodePoints";
        std::vector<AnalyzeMessageResult::Finding> findings;
    };

    Success success;
};

}
