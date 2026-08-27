#pragma once

#include "xros/ai/ai_types.hpp"
#include "xros/ai/ai_request.hpp"
#include <string>
#include <vector>
#include <functional>

// ============================================================
//  UNI AI — Task Planner
//  Decomposes complex multi-step user requests into structured
//  sequential task steps executed by the Action Engine.
// ============================================================

namespace xros {
namespace ai {

enum class TaskStepStatus {
    Pending,
    Executing,
    Completed,
    Failed,
    Skipped
};

struct TaskStep {
    std::string stepId;
    std::string description;            // Human-readable
    AICapability requiredCapability;
    std::string input;                  // Prompt or data for this step
    std::string output;                 // Filled when completed
    TaskStepStatus status = TaskStepStatus::Pending;
    float confidence = 0.0f;
};

struct AITask {
    std::string taskId;
    std::string originalRequest;
    std::vector<TaskStep> steps;
    size_t currentStep = 0;
    bool completed = false;
    bool failed = false;
    std::string finalResult;
};

class TaskPlanner {
public:
    static TaskPlanner& get();

    // Decompose a request into a multi-step task
    AITask plan(const AIRequest& request);

    // Execute a pre-planned task step by step
    // callback is called with intermediate results
    AIResponse executePlan(AITask& task,
                            std::function<void(const TaskStep&)> onStepComplete = nullptr);

    // Check if a request needs multi-step planning or can be single-shot
    bool requiresPlanning(const AIRequest& request) const;

private:
    TaskPlanner() = default;

    // Rule-based planner for common patterns
    AITask buildVisionIdentifyPlan(const AIRequest& request) const;
    AITask buildDocumentSummaryPlan(const AIRequest& request) const;
    AITask buildSimpleQueryPlan(const AIRequest& request) const;

    std::string generateTaskId() const;
    std::string generateStepId(size_t index) const;
};

} // namespace ai
} // namespace xros
