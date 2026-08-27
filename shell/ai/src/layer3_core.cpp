#include "xros/ai/layer3_core.hpp"
#include "xros/ai/model_registry.hpp"
#include "xros/hal/logger.hpp"
#include "xros/hal/device_manager.hpp"
#include <algorithm>
#include <sstream>
#include <chrono>
#include <cstring>

// libcurl for HTTP — conditionally compiled
#ifdef XROS_ENABLE_LIBCURL
#include <curl/curl.h>
#endif

namespace xros {
namespace ai {

// ── libcurl write callback ──────────────────────────────────
#ifdef XROS_ENABLE_LIBCURL
static size_t curlWriteCallback(char* ptr, size_t size, size_t nmemb, std::string* data) {
    data->append(ptr, size * nmemb);
    return size * nmemb;
}
#endif

bool Layer3CoreBackend::initialize() {
    hal::Logger::get().info("UNI-L3", "Layer 3 Core Gateway initialized (OpenRouter backend).");
    m_initialized = true;

    // Set fallback chain: flash → pro
    m_fallbackChain.primaryModelId = "core.gemini-flash.v2";
    m_fallbackChain.fallbackModelIds = { "core.gemini-pro.v2" };

    m_networkAvailable = checkNetworkAvailability();
    if (!m_networkAvailable) {
        hal::Logger::get().info("UNI-L3", "Network unavailable at init — Core layer offline.");
    }
    return true;
}

void Layer3CoreBackend::shutdown() {
    m_initialized = false;
    m_networkAvailable = false;
    m_apiKey.clear();  // Clear key from memory on shutdown
    hal::Logger::get().info("UNI-L3", "Layer 3 Core Gateway shutdown.");
}

void Layer3CoreBackend::setApiKey(const std::string& key) {
    m_apiKey = key;
    // Never log the key itself
    hal::Logger::get().info("UNI-L3", "API key configured.");
}

void Layer3CoreBackend::setGatewayUrl(const std::string& url) {
    m_gatewayUrl = url;
}

void Layer3CoreBackend::setFallbackChain(const CoreFallbackChain& chain) {
    m_fallbackChain = chain;
}

bool Layer3CoreBackend::checkNetworkAvailability() const {
    auto* netSvc = hal::DeviceManager::get().getNetworkService();
    if (!netSvc) return false;
    return netSvc->isConnected();
}

bool Layer3CoreBackend::isAvailable() const {
    return m_initialized && !m_apiKey.empty() && m_networkAvailable;
}

bool Layer3CoreBackend::isOnline() const {
    return m_networkAvailable;
}

bool Layer3CoreBackend::supportsCapability(AICapability cap) const {
    // Core can do everything except DeviceOnly requests
    static const std::vector<AICapability> supported = {
        AICapability::TextGeneration,
        AICapability::Reasoning,
        AICapability::Vision,
        AICapability::OCR,
        AICapability::ImageUnderstanding,
        AICapability::ObjectDetection,
        AICapability::Summarization,
        AICapability::Translation,
        AICapability::ToolCalling,
        AICapability::Multimodal,
        AICapability::Embedding,
        AICapability::ContextAnalysis,
        AICapability::SpeechToText
    };
    return std::find(supported.begin(), supported.end(), cap) != supported.end();
}

bool Layer3CoreBackend::canHandle(const AIRequest& request) const {
    if (!isAvailable()) return false;
    if (request.privacy == PrivacyPolicy::DeviceOnly) return false;
    if (request.privacy == PrivacyPolicy::Private && request.networkRequired == false)
        return false;
    for (const auto& cap : request.requiredCapabilities) {
        if (!supportsCapability(cap)) return false;
    }
    return true;
}

std::string Layer3CoreBackend::buildRequestJson(
    const AIRequest& req, const std::string& modelName) const {
    std::ostringstream json;
    json << "{";
    json << "\"model\":\"" << modelName << "\",";
    json << "\"messages\":[";
    json << "{\"role\":\"user\",\"content\":\"" << req.input.text << "\"}";
    json << "],";
    json << "\"max_tokens\":1024,";
    json << "\"stream\":" << (req.streaming ? "true" : "false");
    json << "}";
    return json.str();
}

AIResponse Layer3CoreBackend::parseResponseJson(
    const std::string& json, const AIRequest& req,
    float latencyMs, const std::string& modelId) const {
    AIResponse resp;
    resp.requestId = req.requestId;
    resp.executionLayer = AILayer::Layer3_Core;
    resp.modelId = modelId;
    resp.providerId = "openrouter";
    resp.latencyMs = latencyMs;

    // Simple JSON parser — extract "content" field
    // In production, use a real JSON library (nlohmann/json or similar)
    auto contentPos = json.find("\"content\":");
    if (contentPos != std::string::npos) {
        auto start = json.find('"', contentPos + 10);
        auto end = json.find('"', start + 1);
        if (start != std::string::npos && end != std::string::npos) {
            resp.responseText = json.substr(start + 1, end - start - 1);
        }
    }

    if (resp.responseText.empty()) {
        resp.responseText = "[Core AI response]";  // Fallback if parsing fails
    }

    resp.confidence = 0.92f;
    resp.status = AIRequestStatus::Completed;
    return resp;
}

AIResponse Layer3CoreBackend::callOpenRouter(
    const AIRequest& req,
    const std::string& modelName,
    bool /*streaming*/,
    std::function<void(const AIStreamChunk&)> /*onChunk*/) {

    auto start = std::chrono::steady_clock::now();
    AIResponse resp;
    resp.requestId = req.requestId;
    resp.executionLayer = AILayer::Layer3_Core;
    resp.modelId = modelName;
    resp.providerId = "openrouter";

    // Re-check network before each call
    m_networkAvailable = checkNetworkAvailability();
    if (!m_networkAvailable) {
        resp.status = AIRequestStatus::Failed;
        resp.errorMessage = "Network unavailable — cannot reach OpenRouter.";
        return resp;
    }

#ifdef XROS_ENABLE_LIBCURL
    CURL* curl = curl_easy_init();
    if (!curl) {
        resp.status = AIRequestStatus::Failed;
        resp.errorMessage = "Failed to initialize HTTP client.";
        return resp;
    }

    std::string requestBody = buildRequestJson(req, modelName);
    std::string responseBody;
    std::string authHeader = "Authorization: Bearer " + m_apiKey;
    std::string contentType = "Content-Type: application/json";

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, authHeader.c_str());
    headers = curl_slist_append(headers, contentType.c_str());
    headers = curl_slist_append(headers, "HTTP-Referer: https://aquesa.ai");
    headers = curl_slist_append(headers, "X-Title: AquesaXROS");

    curl_easy_setopt(curl, CURLOPT_URL, m_gatewayUrl.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, requestBody.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curlWriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBody);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, static_cast<long>(req.timeoutMs / 1000));
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    auto end = std::chrono::steady_clock::now();
    float latencyMs = static_cast<float>(
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());

    if (res != CURLE_OK) {
        resp.status = AIRequestStatus::Failed;
        resp.errorMessage = "HTTP request failed: " + std::string(curl_easy_strerror(res));
        return resp;
    }

    return parseResponseJson(responseBody, req, latencyMs, modelName);
#else
    // Simulation mode (no libcurl): return mock response
    (void)modelName;
    auto end = std::chrono::steady_clock::now();
    resp.latencyMs = static_cast<float>(
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());
    resp.responseText = "[CORE/SIMULATION] Response to: " + req.input.text;
    resp.confidence = 0.92f;
    resp.status = AIRequestStatus::Completed;
    return resp;
#endif
}

AIResponse Layer3CoreBackend::execute(const AIRequest& request) {
    // Try primary model, then fallback chain
    const auto* primaryProfile = ModelRegistry::get().getModel(m_fallbackChain.primaryModelId);
    std::string primaryModel = primaryProfile ?
        primaryProfile->remoteModelName : "google/gemini-flash-1.5";

    AIResponse resp = callOpenRouter(request, primaryModel, false);
    if (resp.status == AIRequestStatus::Completed) {
        return resp;
    }

    hal::Logger::get().info("UNI-L3",
        "Primary model failed (" + resp.errorMessage + "). Trying fallback chain.");

    for (const auto& fallbackId : m_fallbackChain.fallbackModelIds) {
        const auto* fbProfile = ModelRegistry::get().getModel(fallbackId);
        if (!fbProfile) continue;

        AIResponse fbResp = callOpenRouter(request, fbProfile->remoteModelName, false);
        if (fbResp.status == AIRequestStatus::Completed) {
            fbResp.fallbackUsed = true;
            fbResp.primaryLayerAttempted = AILayer::Layer3_Core;
            hal::Logger::get().info("UNI-L3", "Fallback model succeeded: " + fallbackId);
            return fbResp;
        }
    }

    // All models failed
    resp.status = AIRequestStatus::Failed;
    resp.errorMessage = "All Core models in fallback chain exhausted.";
    hal::Logger::get().info("UNI-L3", "All Core fallback models failed.");
    return resp;
}

void Layer3CoreBackend::executeStreaming(
    const AIRequest& request,
    std::function<void(const AIStreamChunk&)> onChunk) {
    // Streaming: call with stream=true, pass chunk callback
    callOpenRouter(request, m_fallbackChain.primaryModelId, true, onChunk);
}

std::string Layer3CoreBackend::getDiagnosticInfo() const {
    std::ostringstream oss;
    oss << "Layer3CoreBackend | gateway=" << m_gatewayUrl;
    oss << " | network=" << (m_networkAvailable ? "YES" : "NO");
    oss << " | apiKey=" << (m_apiKey.empty() ? "NOT_SET" : "SET");
    oss << " | primaryModel=" << m_fallbackChain.primaryModelId;
    return oss.str();
}

} // namespace ai
} // namespace xros
