#pragma once

#include "common/presentation/http/middleware/AuthFilter.hpp"
#include "common/presentation/http/middleware/RequestFilter.hpp"

#include <drogon/HttpController.h>
#include <drogon/utils/coroutine.h>

namespace Coo {

class AnalyzeMessageUseCase;

class AnalyzerController final : public drogon::HttpController<AnalyzerController, false> {
public:

    explicit AnalyzerController(const AnalyzeMessageUseCase& analyzeMessage) : analyzeMessage_(analyzeMessage)
    {
    }

    METHOD_LIST_BEGIN
        ADD_METHOD_TO(AnalyzerController::analyzeMessage, "/api/v1/messages/analyze", drogon::Post, drogon::Options,
                      Common::RequestFilter::classTypeName(), Common::AuthFilter::classTypeName());
    METHOD_LIST_END

    drogon::Task<drogon::HttpResponsePtr> analyzeMessage(drogon::HttpRequestPtr request);

private:
    const AnalyzeMessageUseCase& analyzeMessage_;
};

}
