#include "AnalyzeMessageUseCase.hpp"

#include "common/Consts.hpp"

#include <glaze/util/parse.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Coo {
namespace {

std::string_view replacementFor(std::string_view entityType)
{
    if (entityType == "EMAIL_ADDRESS") return "[EMAIL]";
    if (entityType == "PHONE_NUMBER") return "[PHONE]";
    if (entityType == "TOKEN") return "[TOKEN]";
    if (entityType == "CREDIT_CARD") return "[CARD]";
    if (entityType == "IP_ADDRESS") return "[IP]";
    if (entityType == "UUID") return "[UUID]";
    if (entityType == "PASSWORD") return "[PASSWORD]";
    if (entityType == "LOCATION") return "[LOCATION]";
    return {};
}

}

drogon::Task<std::expected<AnalyzeMessageResult, Common::Error>> AnalyzeMessageUseCase::operator()(
    std::string_view body) const
{
    using Common::Error;
    if (body.size() > Common::Consts::maxTextMessageSizeBytes) {
        co_return std::unexpected(Error::TextMessageSizeLimitExceeded);
    }
    if (body.find_first_not_of(" \t\r\n") == std::string_view::npos || body.find('\0') != std::string_view::npos) {
        co_return std::unexpected(Error::InvalidFieldValue);
    }
    if (!glz::validate_utf8(body.data(), body.size())) {
        co_return std::unexpected(Error::InvalidFieldValue);
    }
    const auto codePointCount = static_cast<std::size_t>(std::ranges::count_if(body, [](unsigned char byte) {
        return (byte & 0xc0) != 0x80;
    }));

    auto detected = co_await analyzer_.analyze(body);
    if (!detected) {
        co_return std::unexpected(detected.error());
    }
    AnalyzeMessageResult result;
    result.findings.reserve(detected->size());
    for (auto& finding : *detected) {
        const auto replacement = replacementFor(finding.entityType);
        if (finding.start >= finding.end || finding.end > codePointCount ||
            !std::isfinite(finding.score) || finding.score < 0 || finding.score > 1 ||
            replacement.empty()) {
            co_return std::unexpected(Error::AnalyzerUnavailable);
        }
        result.findings.push_back({std::move(finding.entityType), finding.start, finding.end,
                                   finding.score, std::string(replacement)});
    }
    co_return result;
}

}
