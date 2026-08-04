#pragma once

#include <RmlUi/Core/SystemInterface.h>
#include "xros/hal/device_manager.hpp"

namespace xros {

class RmlUiSystemInterface : public Rml::SystemInterface {
public:
    RmlUiSystemInterface() = default;
    virtual ~RmlUiSystemInterface() = default;

    // Get the number of seconds elapsed since the start of the application.
    double GetElapsedTime() override;

    // Log a message.
    bool LogMessage(Rml::Log::Type type, const Rml::String& message) override;
};

} // namespace xros
