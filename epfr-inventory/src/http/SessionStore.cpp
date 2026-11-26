#include "SessionStore.h"

#include "../core/Util.h"

std::string SessionStore::create(long long userId) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::time_t now = std::time(nullptr);

    // drop expired sessions now and then so the map does not grow forever
    for (auto it = sessions_.begin(); it != sessions_.end();) {
        if (now - it->second.lastSeen > idleSeconds_) it = sessions_.erase(it);
        else ++it;
    }

    std::string token = util::randomHex(32);
    sessions_[token] = {userId, now};
    return token;
}

std::optional<long long> SessionStore::lookup(const std::string& token) {
    if (token.empty()) return std::nullopt;
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = sessions_.find(token);
    if (it == sessions_.end()) return std::nullopt;

    std::time_t now = std::time(nullptr);
    if (now - it->second.lastSeen > idleSeconds_) {
        sessions_.erase(it);
        return std::nullopt;
    }
    it->second.lastSeen = now;
    return it->second.userId;
}

void SessionStore::destroy(const std::string& token) {
    std::lock_guard<std::mutex> lock(mutex_);
    sessions_.erase(token);
}
