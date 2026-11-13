#include "api/http/HealthController.hpp"

#include <drogon/HttpAppFramework.h>
#include <trantor/utils/Logger.h>

#include <cstdint>
#include <string>

int main()
{
    constexpr auto listenAddress = "127.0.0.1";
    constexpr std::uint16_t listenPort = 8080;

    auto& app = drogon::app();
    registerHealthEndpoint(app);
    app.addListener(listenAddress, listenPort);
    app.registerBeginningAdvice([&app, listenAddress, listenPort] {
        const std::string baseUrl = std::string("http://") + listenAddress + ":" +
                                    std::to_string(listenPort);
        LOG_INFO << "CooChat HTTP server at " << baseUrl
                 << " (" << app.getThreadNum() << " I/O threads)";
        LOG_INFO << "Health check at " << baseUrl << healthPath;
    });
    app.run();
}
