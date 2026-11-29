#include "PresidioAnalyzer.hpp"

#include "common/presentation/ParseDto.hpp"

#include <drogon/HttpClient.h>
#include <drogon/HttpRequest.h>
#include <trantor/net/EventLoop.h>
#include <trantor/utils/Logger.h>

#include <array>
#include <exception>
#include <utility>

namespace Coo {
namespace {

struct PresidioRequest {
    std::string_view text;
    std::string_view language = "en";
    std::array<std::string_view, 8> entities{
        "EMAIL_ADDRESS", "PHONE_NUMBER", "CREDIT_CARD", "IP_ADDRESS", "TOKEN", "UUID", "PASSWORD", "LOCATION",
    };
    double score_threshold = 0.3;
    bool return_decision_process = false;
};

struct PresidioFinding {
    std::string entity_type;
    std::size_t start;
    std::size_t end;
    double score;
};

struct PresidioJsonOptions : glz::opts {
    bool escape_control_characters = true;
};

}

PresidioAnalyzer::PresidioAnalyzer(std::string baseUrl) : baseUrl_(std::move(baseUrl))
{
}

drogon::Task<std::expected<std::vector<SensitiveDataFinding>, Common::Error>> PresidioAnalyzer::analyze(
    std::string_view body) const
{
    using Common::Error;
    if (baseUrl_.empty()) {
        co_return std::unexpected(Error::AnalyzerUnavailable);
    }
    auto json = glz::write<PresidioJsonOptions{}>(PresidioRequest{.text = body});
    if (!json) {
        co_return std::unexpected(Error::InternalServerError);
    }

    try {
        auto client = drogon::HttpClient::newHttpClient(baseUrl_, trantor::EventLoop::getEventLoopOfCurrentThread());
        if (!client) {
            co_return std::unexpected(Error::AnalyzerUnavailable);
        }
        auto request = drogon::HttpRequest::newHttpRequest();
        request->setMethod(drogon::Post);
        request->setPath("/analyze");
        request->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        request->setBody(std::move(*json));
        const auto response = co_await client->sendRequestCoro(std::move(request), 3.0);
        if (!response || response->statusCode() != drogon::k200OK) {
            LOG_WARN << "Presidio не выполнил анализ сообщения";
            co_return std::unexpected(Error::AnalyzerUnavailable);
        }
        auto findings = parseDto<std::vector<PresidioFinding>>(response->body());
        if (!findings) {
            LOG_WARN << "Presidio вернул некорректный ответ";
            co_return std::unexpected(Error::AnalyzerUnavailable);
        }
        std::vector<SensitiveDataFinding> result;
        result.reserve(findings->size());
        for (auto& finding : *findings) {
            result.push_back({std::move(finding.entity_type), finding.start, finding.end, finding.score});
        }
        co_return result;
    } catch (const std::exception&) {
        LOG_WARN << "Не получилось обратиться к Presidio";
        co_return std::unexpected(Error::AnalyzerUnavailable);
    }
}

}
