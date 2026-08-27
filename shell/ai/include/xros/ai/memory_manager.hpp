#pragma once

#include "xros/ai/ai_types.hpp"
#include <string>
#include <vector>
#include <map>
#include <deque>
#include <mutex>
#include <cstdint>

// ============================================================
//  UNI AI — Memory Manager
//  Scoped, permission-controlled, expirable AI memory.
//  Tracks conversation context, task state, session memory,
//  user preferences, and long-term learnings.
// ============================================================

namespace xros {
namespace ai {

enum class MemoryScope {
    Request,        // Lives for a single request, auto-discarded
    Task,           // Lives for multi-step task duration
    Session,        // Lives for the current user session
    User,           // Persists across sessions (explicit only)
    Application     // Scoped to a specific application ID
};

struct MemoryEntry {
    std::string key;
    std::string value;
    MemoryScope scope = MemoryScope::Session;
    std::string applicationId;          // For Application scope
    uint64_t createdAtMs = 0;
    uint64_t expiresAtMs = 0;          // 0 = no expiry
    bool isPersistent = false;          // User-explicit save
};

struct ConversationTurn {
    std::string role;                   // "user" or "assistant"
    std::string content;
    uint64_t timestampMs = 0;
};

class MemoryManager {
public:
    static MemoryManager& get();

    void initialize();
    void shutdown();

    // Key-value memory store
    void set(const std::string& key, const std::string& value,
             MemoryScope scope, const std::string& appId = "");
    std::string get(const std::string& key,
                    const std::string& appId = "",
                    const std::string& defaultVal = "") const;
    bool has(const std::string& key, const std::string& appId = "") const;
    void remove(const std::string& key, const std::string& appId = "");
    void clearScope(MemoryScope scope, const std::string& appId = "");

    // Conversation history (short-term)
    void addConversationTurn(const std::string& sessionId,
                              const std::string& role,
                              const std::string& content);
    std::vector<ConversationTurn> getConversationHistory(
        const std::string& sessionId, size_t maxTurns = 20) const;
    void clearConversation(const std::string& sessionId);

    // Expiry
    void pruneExpired();

private:
    MemoryManager() = default;
    mutable std::mutex m_mutex;

    std::map<std::string, MemoryEntry> m_store;
    std::map<std::string, std::deque<ConversationTurn>> m_conversations;

    std::string makeKey(const std::string& key, const std::string& appId) const;
};

} // namespace ai
} // namespace xros
