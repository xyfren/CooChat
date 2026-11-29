#include "AnalyzerController.hpp"

#include "analizer/application/usecases/AnalyzeMessageUseCase.hpp"
#include "analizer/presentation/http/dto/AnalyzeMessageDtos.hpp"
#include "common/presentation/ParseDto.hpp"
#include "common/presentation/http/HttpErrorResponse.hpp"
#include "common/presentation/http/HttpResponseBuilder.hpp"

#include <utility>

namespace Coo {

drogon::Task<drogon::HttpResponsePtr> AnalyzerController::analyzeMessage(drogon::HttpRequestPtr request)
{
    auto input = parseDto<AnalyzeMessageRequestDto, true>(request->body());
    if (!input) {
        co_return Common::httpErrorResponse(*request, input.error());
    }
    auto result = co_await analyzeMessage_(input->body);
    if (!result) {
        co_return Common::httpErrorResponse(*request, result.error());
    }
    co_return Common::jsonResponse(drogon::k200OK, AnalyzeMessageResponseDto{
        .success = {
            .findings = std::move(result->findings),
        },
    });
}

}
