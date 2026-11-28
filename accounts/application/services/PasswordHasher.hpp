#pragma once

#include "common/Error.hpp"

#include <drogon/utils/coroutine.h>
#include <trantor/net/EventLoopThreadPool.h>

#include <cstddef>
#include <expected>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>

namespace Coo {

class PasswordHasher {
public:
    PasswordHasher();

    drogon::Task<std::expected<std::string, Common::Error>> hash(std::string password) const;
    
    drogon::Task<std::expected<bool, Common::Error>> verify(std::string password, std::optional<std::string> hash) const;
    
    drogon::Task<> stop();

private:
    static std::string hashSync(std::string_view password);
    drogon::Task<bool> run(std::function<void()> task) const;

    static constexpr std::size_t maxTasks = 8;
    std::string dummyHash_;
    mutable std::mutex mutex_;
    mutable std::size_t pending_ = 0;
    bool stopping_ = false;
    mutable trantor::EventLoopThreadPool workers_{2, "argon2"};
};

} // конец Coo
