#include "xros/ai/task_planner.hpp"
#include "xros/ai/ai_orchestrator.hpp"
#include "xros/hal/logger.hpp"
#include <chrono>
#include <sstream>
#include <algorithm>
#include <cstdint>

namespace xros {
namespace ai {

TaskPlanner& TaskPlanner::get() {
    static TaskPlanner instance;
    return instance;
}

std::string TaskPlanner::generateTaskId() const {
    auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    return "task_" + std::to_string(now & 0xFFFFFFFF);
}

std::string TaskPlanner::generateStepId(size_t index) const {
    return "step_" + std::to_string(index);
}

bool TaskPlanner::requiresPlanning(const AIRequest& request) const {
    if (!request.input.hasText) return false;

    const std::string& text = request.input.text;
    std::string lower = text;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    // Multi-step patterns
    if (lower.find("and then") != std::string::npos) return true;
    if (lower.find("first") != std::string::npos && lower.find("then") != std::string::npos)
        return true;
    if (lower.find("what") != std::string::npos && request.input.hasImage) return true;
    if (lower.find("explain") != std::string::npos && request.input.hasImage) return true;
    if (lower.find("translate") != std::string::npos &&
        lower.find("and") != std::string::npos) return true;

    return false;
}

AITask TaskPlanner::plan(const AIRequest& request) {
    const std::string& text = request.input.text;
    std::string lower = text;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);

    // Route to appropriate plan builder
    if (request.input.hasImage &&
        (lower.find("what") != std::string::npos ||
         lower.find("identify") != std::string::npos ||
         lower.find("looking at") != std::string::npos)) {
        return buildVisionIdentifyPlan(request);
    }

    if ((lower.find("explain") != std::string::npos ||
         lower.find("summarize") != std::string::npos) && request.input.hasImage) {
        return buildDocumentSummaryPlan(request);
    }

    return buildSimpleQueryPlan(request);
}

AITask TaskPlanner::buildVisionIdentifyPlan(const AIRequest& request) const {
    AITask task;
    task.taskId = generateTaskId();
    task.originalRequest = request.input.text;

    // Step 1: Local classification for quick answer
    TaskStep step1;
    step1.stepId = generateStepId(0);
    step1.description = "Local visual classification";
    step1.requiredCapability = AICapability::Vision;
    step1.input = "Classify the primary object or scene in this image.";
    task.steps.push_back(step1);

    // Step 2: If confidence low, escalate to image understanding
    TaskStep step2;
    step2.stepId = generateStepId(1);
    step2.description = "Deep image understanding (if confidence < 0.70)";
    step2.requiredCapability = AICapability::ImageUnderstanding;
    step2.input = request.input.text;
    task.steps.push_back(step2);

    return task;
}

AITask TaskPlanner::buildDocumentSummaryPlan(const AIRequest& request) const {
    AITask task;
    task.taskId = generateTaskId();
    task.originalRequest = request.input.text;

    // Step 1: OCR
    TaskStep step1;
    step1.stepId = generateStepId(0);
    step1.description = "Extract text via OCR";
    step1.requiredCapability = AICapability::OCR;
    step1.input = "Extract all readable text from this image.";
    task.steps.push_back(step1);

    // Step 2: Summarize extracted text
    TaskStep step2;
    step2.stepId = generateStepId(1);
    step2.description = "Summarize extracted text";
    step2.requiredCapability = AICapability::Summarization;
    step2.input = request.input.text;  // Will be filled with OCR output at runtime
    task.steps.push_back(step2);

    return task;
}

AITask TaskPlanner::buildSimpleQueryPlan(const AIRequest& request) const {
    AITask task;
    task.taskId = generateTaskId();
    task.originalRequest = request.input.text;

    TaskStep step;
    step.stepId = generateStepId(0);
    step.description = "Single-step query";
    step.requiredCapability = AICapability::TextGeneration;
    step.input = request.input.text;
    task.steps.push_back(step);

    return task;
}

AIResponse TaskPlanner::executePlan(
    AITask& task,
    std::function<void(const TaskStep&)> onStepComplete) {

    hal::Logger::get().info("UNI-Planner",
        "Executing plan: " + task.taskId +
        " | steps=" + std::to_string(task.steps.size()));

    AIResponse finalResponse;
    std::string accumulatedContext;

    for (size_t i = 0; i < task.steps.size(); ++i) {
        TaskStep& step = task.steps[i];
        task.currentStep = i;
        step.status = TaskStepStatus::Executing;

        // Build request for this step
        AIRequest stepReq;
        stepReq.requestId = task.taskId + "_" + step.stepId;
        stepReq.input.text = accumulatedContext.empty() ?
            step.input : (step.input + "\n\nPrevious context: " + accumulatedContext);
        stepReq.input.hasText = true;
        stepReq.requiredCapabilities = { step.requiredCapability };
        stepReq.allowFallback = true;

        AIResponse stepResp = AIOrchestrator::get().route(stepReq);

        step.output = stepResp.responseText;
        step.confidence = stepResp.confidence;

        if (stepResp.status == AIRequestStatus::Completed) {
            step.status = TaskStepStatus::Completed;
            accumulatedContext = stepResp.responseText;
        } else {
            step.status = TaskStepStatus::Failed;
            task.failed = true;
        }

        if (onStepComplete) onStepComplete(step);

        finalResponse = stepResp;

        // Stop if step failed and no fallback
        if (step.status == TaskStepStatus::Failed) break;
    }

    task.completed = !task.failed;
    task.finalResult = finalResponse.responseText;
    return finalResponse;
}

} // namespace ai
} // namespace xros
