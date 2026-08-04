#include "rmlui_system_interface.h"
#include <iostream>

namespace xros {

double RmlUiSystemInterface::GetElapsedTime() {
    auto* timeService = hal::DeviceManager::get().getTimeService();
    if (timeService) {
        return (double)timeService->getMonotonicTimeUs() / 1000000.0;
    }
    return 0.0;
}

bool RmlUiSystemInterface::LogMessage(Rml::Log::Type type, const Rml::String& message) {
    std::string prefix;
    switch (type) {
        case Rml::Log::LT_ERROR:   prefix = "[RmlUi Error] "; break;
        case Rml::Log::LT_ASSERT:  prefix = "[RmlUi Assert] "; break;
        case Rml::Log::LT_WARNING: prefix = "[RmlUi Warning] "; break;
        case Rml::Log::LT_INFO:    prefix = "[RmlUi Info] "; break;
        case Rml::Log::LT_DEBUG:   prefix = "[RmlUi Debug] "; break;
        default: break;
    }
    std::cout << prefix << message << "\n";
    return true;
}

} // namespace xros
