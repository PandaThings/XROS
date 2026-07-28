#include "xr_session.h"
#include <iostream>
#include <cstring>

namespace xros {

// OpenXR error check helper
#define XR_CHECK(res, msg) \
    if (XR_FAILED(res)) { \
        std::cerr << "XRSession Error: " << msg << " (" << res << ")\n"; \
        return false; \
    }

bool XRSession::init() {
    std::cout << "XRSession: Initializing OpenXR...\n";

    // PIVOT: Bypass OpenXR initialization completely in software rendering mode 
    // to avoid the Vulkan loader abort() bug with lavapipe.
    if (std::getenv("LIBGL_ALWAYS_SOFTWARE") != nullptr) {
        std::cout << "XRSession: Software rendering detected. Bypassing OpenXR hardware probe to prevent Vulkan loader crash.\n";
        std::cout << "XRSession: Active mode: SIMULATION.\n";
        m_mode = XRMode::Simulation;
        m_initialised = true;
        return true;
    }

    // 1. Enumerate extensions (just for logging/validation)
    uint32_t extCount = 0;
    xrEnumerateInstanceExtensionProperties(nullptr, 0, &extCount, nullptr);
    std::vector<XrExtensionProperties> extProps(extCount, {XR_TYPE_EXTENSION_PROPERTIES});
    xrEnumerateInstanceExtensionProperties(nullptr, extCount, &extCount, extProps.data());

    std::cout << "XRSession: Found " << extCount << " OpenXR extensions.\n";
    
    // We don't require any specific extensions for this basic milestone yet.
    // In Milestone 3 we will require XR_KHR_vulkan_enable.

    // 2. Create Instance
    XrInstanceCreateInfo createInfo = {XR_TYPE_INSTANCE_CREATE_INFO};
    strncpy(createInfo.applicationInfo.applicationName, "XROS Shell", XR_MAX_APPLICATION_NAME_SIZE);
    createInfo.applicationInfo.applicationVersion = 1;
    strncpy(createInfo.applicationInfo.engineName, "XROS RenderManager", XR_MAX_ENGINE_NAME_SIZE);
    createInfo.applicationInfo.engineVersion = 1;
    createInfo.applicationInfo.apiVersion = XR_CURRENT_API_VERSION;

    XrResult res = xrCreateInstance(&createInfo, &m_instance);
    if (XR_FAILED(res)) {
        std::cerr << "XRSession: Failed to create OpenXR instance. Falling back to Simulation mode.\n";
        m_mode = XRMode::Simulation;
        return true; // Soft fail - we continue in dev mode
    }

    // 3. Query Instance Properties
    XrInstanceProperties instanceProps = {XR_TYPE_INSTANCE_PROPERTIES};
    xrGetInstanceProperties(m_instance, &instanceProps);
    m_info.runtimeName = instanceProps.runtimeName;
    m_info.runtimeVersion = xrVersionString(instanceProps.runtimeVersion);
    std::cout << "XRSession: Connected to Runtime: " << m_info.runtimeName << " v" << m_info.runtimeVersion << "\n";

    // 4. Try to get XR System (HMD)
    if (!probeSystem()) {
        std::cout << "XRSession: No physical XR system found. Active mode: SIMULATION.\n";
        m_mode = XRMode::Simulation;
    } else {
        std::cout << "XRSession: Physical XR system acquired. Active mode: HARDWARE.\n";
        m_mode = XRMode::Hardware;
    }

    m_initialised = true;
    return true;
}

bool XRSession::probeSystem() {
    XrSystemGetInfo systemInfo = {XR_TYPE_SYSTEM_GET_INFO};
    systemInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    
    XrResult res = xrGetSystem(m_instance, &systemInfo, &m_systemId);
    if (XR_FAILED(res) || m_systemId == XR_NULL_SYSTEM_ID) {
        return false;
    }

    XrSystemProperties systemProps = {XR_TYPE_SYSTEM_PROPERTIES};
    xrGetSystemProperties(m_instance, m_systemId, &systemProps);
    
    m_info.systemName = systemProps.systemName;
    std::cout << "XRSession: System Name: " << m_info.systemName << "\n";
    std::cout << "XRSession: Max layers: " << systemProps.graphicsProperties.maxLayerCount << "\n";

    return true;
}

void XRSession::shutdown() {
    if (m_instance != XR_NULL_HANDLE) {
        xrDestroyInstance(m_instance);
        m_instance = XR_NULL_HANDLE;
    }
}

std::string XRSession::statusString() const {
    if (m_mode == XRMode::Simulation) {
        return "SIMULATION (No HMD detected)";
    }
    return "HARDWARE: " + m_info.systemName + " [" + m_info.runtimeName + "]";
}

std::string XRSession::xrVersionString(XrVersion v) const {
    return std::to_string(XR_VERSION_MAJOR(v)) + "." +
           std::to_string(XR_VERSION_MINOR(v)) + "." +
           std::to_string(XR_VERSION_PATCH(v));
}

} // namespace xros
