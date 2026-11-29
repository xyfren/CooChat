#pragma once

#include "common/Error.hpp"

#include <drogon/utils/coroutine.h>

#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

namespace Coo {

struct SensitiveDataFinding {
    std::string entityType;
    std::size_t start;
    std::size_t end;
    double score;
};

class ISensitiveDataAnalyzer {
public:
    virtual ~ISensitiveDataAnalyzer() = default;

    virtual drogon::Task<std::expected<std::vector<SensitiveDataFinding>, Common::Error>> analyze(
        std::string_view body) const = 0;
};

}
