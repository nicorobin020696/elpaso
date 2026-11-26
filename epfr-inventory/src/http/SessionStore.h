#pragma once

#include <ctime>
#include <map>
#include <mutex>
#include <optional>
#include <string>

class SessionStore {
public:
    explicit SessionStore(int idleSeconds = 8 * 3600) : idleSeconds_(idleSeconds) {}

    std::string create(long long userId);
    std::optional<long long> lookup(const std::string& token);
    void destroy(const std::string& token);

private:
    struct Session {
        long long userId = 0;
        std::time_t lastSeen = 0;
    };

    int idleSeconds_;
    std::mutex mutex_;
    std::map<std::string, Session> sessions_;
};
