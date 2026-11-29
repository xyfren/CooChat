#pragma once

#include "analizer/application/ports/ISensitiveDataAnalyzer.hpp"

namespace Coo {

class PresidioAnalyzer final : public ISensitiveDataAnalyzer {
public:
    explicit PresidioAnalyzer(std::string baseUrl);

    drogon::Task<std::expected<std::vector<SensitiveDataFinding>, Common::Error>> analyze(
        std::string_view body) const override;

private:
    std::string baseUrl_;
};

}
