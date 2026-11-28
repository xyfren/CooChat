#include "PasswordHasher.hpp"

#include <boost/scope/scope_exit.hpp>
#include <sodium.h>

#include <array>
#include <stdexcept>
#include <utility>

namespace Coo {

PasswordHasher::PasswordHasher()
    : dummyHash_(hashSync("unused login verification password"))
{
    workers_.start();
}

drogon::Task<std::expected<std::string, Common::Error>> PasswordHasher::hash(std::string password) const
{
    std::string result;
    if (!(co_await run([&] { result = hashSync(password); }))) {
        co_return std::unexpected(Common::Error::AuthBusy);
    }
    co_return result;
}

drogon::Task<std::expected<bool, Common::Error>> PasswordHasher::verify(
    std::string password, std::optional<std::string> hash) const
{
    bool matches = false;
    // Для неизвестного аккаунта всё равно выполняем Argon2, но вход не разрешаем
    const auto& encoded = hash ? *hash : dummyHash_;
    if (!(co_await run([&] {
            matches = crypto_pwhash_str_verify(encoded.c_str(), password.data(), password.size()) == 0;
        }))) {
        co_return std::unexpected(Common::Error::AuthBusy);
    }
    co_return matches && hash.has_value();
}

drogon::Task<bool> PasswordHasher::run(std::function<void()> task) const
{
    auto* ioLoop = trantor::EventLoop::getEventLoopOfCurrentThread();
    if (!ioLoop) {
        throw std::logic_error("Операция с паролем должна запускаться из event loop");
    }
    {
        std::lock_guard lock(mutex_);
        if (stopping_ || pending_ >= maxTasks) {
            co_return false;
        }
        ++pending_;
    }
    const boost::scope::scope_exit release([this] {
        std::lock_guard lock(mutex_);
        --pending_;
    });
    co_await drogon::queueInLoopCoro(workers_.getNextLoop(), std::move(task), ioLoop);

    std::lock_guard lock(mutex_);
    co_return !stopping_;
}

drogon::Task<> PasswordHasher::stop()
{
    {
        std::lock_guard lock(mutex_);
        stopping_ = true;
    }
    auto* loop = trantor::EventLoop::getEventLoopOfCurrentThread();
    for (;;) {
        {
            std::lock_guard lock(mutex_);
            if (pending_ == 0) {
                co_return;
            }
        }
        co_await drogon::sleepCoro(loop, 0.01);
    }
}

std::string PasswordHasher::hashSync(std::string_view password)
{
    static const int status = sodium_init();
    if (status < 0) {
        throw std::runtime_error("Не получилось запустить libsodium");
    }
    std::array<char, crypto_pwhash_STRBYTES> hash{};
    if (crypto_pwhash_str_alg(hash.data(), password.data(), password.size(),
                             crypto_pwhash_OPSLIMIT_INTERACTIVE, crypto_pwhash_MEMLIMIT_INTERACTIVE,
                             crypto_pwhash_ALG_ARGON2ID13) != 0) {
        throw std::runtime_error("Не получилось посчитать хеш пароля");
    }
    return hash.data();
}

} // конец Coo
