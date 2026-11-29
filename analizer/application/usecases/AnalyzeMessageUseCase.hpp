#pragma once

#include "analizer/application/ports/ISensitiveDataAnalyzer.hpp"

namespace Coo {

struct AnalyzeMessageResult {
    struct Finding {
        std::string entityType;
        std::size_t start;
        std::size_t end;
        double score;
        std::string replacement;
    };

    std::vector<Finding> findings;
};

class AnalyzeMessageUseCase {
public:
    explicit AnalyzeMessageUseCase(const ISensitiveDataAnalyzer& analyzer) : analyzer_(analyzer)
    {
    }

    drogon::Task<std::expected<AnalyzeMessageResult, Common::Error>> operator()(std::string_view body) const;

private:
    const ISensitiveDataAnalyzer& analyzer_;
};

}