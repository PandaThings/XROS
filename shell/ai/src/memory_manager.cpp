#include "xros/ai/memory_manager.hpp"
#include "xros/hal/logger.hpp"
#include <chrono>
#include <sstream>

namespace xros {
namespace ai {

MemoryManager& MemoryManager::get() {
    static MemoryManager instance;
    return instance;
}

void MemoryManager::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_store.clear();
    m_conversations.clear();
    hal::Logger::get().info("UNI-Memory", "Memory Manager initialized.");
}

void MemoryManager::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);
    // Clear non-persistent session memory
    auto it = m_store.begin();
    while (it != m_store.end()) {
        if (!it->second.isPersistent) {
            it = m_store.erase(it);
        } else {
            ++it;
        }
    }
    hal::Logger::get().info("UNI-Memory", "Memory Manager shutdown (session memory cleared).");
}

std::string MemoryManager::makeKey(const std::string& key, const std::string& appId) const {
    return appId.empty() ? key : (appId + "::" + key);
}

void MemoryManager::set(const std::string& key, const std::string& value,
                         MemoryScope scope, const std::string& appId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    MemoryEntry entry;
    entry.key = key;
    entry.value = value;
    entry.scope = scope;
    entry.applicationId = appId;

    auto now = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    entry.createdAtMs = now;

    // Set expiry based on scope
    switch (scope) {
        case MemoryScope::Request:
            entry.expiresAtMs = now + 5000;       // 5 seconds
            break;
        case MemoryScope::Task:
            entry.expiresAtMs = now + 300000;     // 5 minutes
            break;
        case MemoryScope::Session:
            entry.expiresAtMs = 0;               // Session lifetime
            break;
        case MemoryScope::User:
        case MemoryScope::Application:
            entry.isPersistent = true;
            entry.expiresAtMs = 0;
            break;
    }

    m_store[makeKey(key, appId)] = entry;
}

std::string MemoryManager::get(const std::string& key,
                                const std::string& appId,
                                const std::string& defaultVal) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_store.find(makeKey(key, appId));
    if (it == m_store.end()) return defaultVal;

    // Check expiry
    if (it->second.expiresAtMs > 0) {
        auto now = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count());
        if (now > it->second.expiresAtMs) return defaultVal;
    }

    return it->second.value;
}

bool MemoryManager::has(const std::string& key, const std::string& appId) const {
    return !get(key, appId).empty();
}

void MemoryManager::remove(const std::string& key, const std::string& appId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_store.erase(makeKey(key, appId));
}

void MemoryManager::clearScope(MemoryScope scope, const std::string& appId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_store.begin();
    while (it != m_store.end()) {
        if (it->second.scope == scope &&
            (appId.empty() || it->second.applicationId == appId)) {
            it = m_store.erase(it);
        } else {
            ++it;
        }
    }
}

void MemoryManager::addConversationTurn(const std::string& sessionId,
                                         const std::string& role,
                                         const std::string& content) {
    std::lock_guard<std::mutex> lock(m_mutex);
    ConversationTurn turn;
    turn.role = role;
    turn.content = content;
    turn.timestampMs = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());

    auto& convo = m_conversations[sessionId];
    convo.push_back(turn);

    // Keep max 100 turns per session
    while (convo.size() > 100) {
        convo.pop_front();
    }
}

std::vector<ConversationTurn> MemoryManager::getConversationHistory(
    const std::string& sessionId, size_t maxTurns) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_conversations.find(sessionId);
    if (it == m_conversations.end()) return {};

    const auto& convo = it->second;
    if (convo.size() <= maxTurns) {
        return std::vector<ConversationTurn>(convo.begin(), convo.end());
    }
    auto start = convo.end() - static_cast<std::ptrdiff_t>(maxTurns);
    return std::vector<ConversationTurn>(start, convo.end());
}

void MemoryManager::clearConversation(const std::string& sessionId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_conversations.erase(sessionId);
}

void MemoryManager::pruneExpired() {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto now = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
    auto it = m_store.begin();
    while (it != m_store.end()) {
        if (it->second.expiresAtMs > 0 && now > it->second.expiresAtMs) {
            it = m_store.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace ai
} // namespace xros
