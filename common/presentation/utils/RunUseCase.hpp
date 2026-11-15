#pragma once

#include "common/presentation/error/HttpErrorResponse.hpp"

#include <trantor/utils/ConcurrentTaskQueue.h>
#include <trantor/utils/Logger.h>

#include <cstddef>
#include <exception>
#include <functional>
#include <type_traits>
#include <utility>

namespace Coo::Common {

struct UseCaseQueueOptions {
    std::size_t maxQueuedTasks;
    Error busyError;
};

// Use case должен жить до завершения задачи
template<class UseCase, class Input, class OnSuccess>
void runUseCase(trantor::ConcurrentTaskQueue& workers, UseCaseQueueOptions options,
                const drogon::HttpRequestPtr& request,
                std::function<void(const drogon::HttpResponsePtr&)> respond,
                UseCase& useCase, Input input, OnSuccess onSuccess)
{
    if (workers.getTaskCount() >= options.maxQueuedTasks) {
        respond(httpErrorResponse(*request, options.busyError));
        return;
    }

    workers.runTaskInQueue([request, respond = std::move(respond), &useCase,
                            input = std::move(input), onSuccess = std::move(onSuccess)] {
        drogon::HttpResponsePtr response;
        try {
            auto result = useCase(input);
            if (!result) {
                response = httpErrorResponse(*request, result.error());
            } else if constexpr (std::is_void_v<typename decltype(result)::value_type>) {
                response = onSuccess();
            } else {
                response = onSuccess(std::move(*result));
            }
        } catch (const std::exception&) {
            LOG_ERROR << "Не получилось обработать запрос";
            response = httpErrorResponse(*request, Error::InternalServerError);
        }
        respond(response);
    });
}

} // конец Coo::Common
