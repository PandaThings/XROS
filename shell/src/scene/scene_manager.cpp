#include "scene_manager.h"
#include "grid_floor.h"
#include "spatial_panel.h"
#include <iostream>
#include <ctime>
#include <sstream>
#include <glm/gtc/type_ptr.hpp>

#include "vs_basic.spirv.h"
#include "fs_basic.spirv.h"
#include "vs_basic.glsl.h"
#include "fs_basic.glsl.h"

#include "xros/hal/device_manager.hpp"
#include "xros/ai/ai_service.hpp"

namespace xros {

bool SceneManager::init(RenderManager& rm) {
    std::cout << "SceneManager: Initializing basic spatial scene...\n";

    m_program = rm.loadShaderPair(
        vs_basic_spirv, sizeof(vs_basic_spirv),
        fs_basic_spirv, sizeof(fs_basic_spirv),
        vs_basic_glsl,  sizeof(vs_basic_glsl),
        fs_basic_glsl,  sizeof(fs_basic_glsl),
        "basic"
    );

    if (!bgfx::isValid(m_program)) {
        std::cerr << "SceneManager: Failed to load basic shaders.\n";
        return false;
    }

    m_grid = std::make_unique<GridFloor>();
    if (!m_grid->init()) return false;

    // Center HUD Panel
    m_statusPanel = std::make_unique<SpatialPanel>();
    if (!m_statusPanel->init()) return false;
    m_statusPanel->setTransform(glm::vec3(0.0f, 1.7f, 0.0f));

    // Left Spatial Panel: Spatial Clock App (com.aquesa.clock)
    m_clockPanel = std::make_unique<SpatialPanel>();
    if (!m_clockPanel->init()) return false;
    m_clockPanel->setTransform(glm::vec3(-1.1f, 1.2f, 0.0f));

    // Right Spatial Panel: System Monitor App (com.aquesa.systemmonitor)
    m_monitorPanel = std::make_unique<SpatialPanel>();
    if (!m_monitorPanel->init()) return false;
    m_monitorPanel->setTransform(glm::vec3(1.1f, 1.2f, 0.0f));

    return true;
}

void SceneManager::update(float dt) {
    (void)dt;

    // Update Clock Panel
    if (m_clockPanel) {
        std::time_t t = std::time(nullptr);
        char timeBuf[32], dateBuf[32];
        std::strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", std::localtime(&t));
        std::strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d", std::localtime(&t));
        m_clockPanel->setLines({
            "SPATIAL CLOCK (com.aquesa.clock)",
            std::string("TIME: ") + timeBuf,
            std::string("DATE: ") + dateBuf,
            "STATUS: RUNNING (SDK App)"
        });
    }

    // Update System Monitor Panel
    if (m_monitorPanel) {
        auto* powerSvc = hal::DeviceManager::get().getPowerService();
        auto* storageSvc = hal::DeviceManager::get().getStorageService();
        
        int battery = powerSvc ? powerSvc->getBatteryPercentage() : 100;
        int temp = powerSvc ? static_cast<int>(powerSvc->getCpuTemperature()) : 45;
        uint64_t freeStorage = storageSvc ? storageSvc->getStorageInfo("/").freeBytes / (1024 * 1024) : 7671;

        std::ostringstream l1, l2, l3;
        l1 << "CPU TEMP: " << temp << " C";
        l2 << "BATTERY:  " << battery << " %";
        l3 << "STORAGE:  " << freeStorage << " MB FREE";

        m_monitorPanel->setLines({
            "SYSTEM MONITOR (com.aquesa.systemmonitor)",
            l1.str(),
            l2.str(),
            l3.str()
        });
    }

    // Update Center HUD Status Panel
    if (m_statusPanel) {
        std::string aiStateStr = "UNI AI: " + ai::to_string(ai::AIService::get().getState());
        m_statusPanel->setLines({
            "AQUESA XROS KERNEL",
            aiStateStr,
            "SPATIAL COMPOSITOR: ACTIVE",
            "3D WINDOWS: 2 OPEN"
        });
    }
}

void SceneManager::render(const glm::mat4& view, const glm::mat4& proj) {
    bgfx::setViewTransform(RenderManager::VIEW_3D, glm::value_ptr(view), glm::value_ptr(proj));

    // viewProj matrix used by the shaders
    glm::mat4 vp = proj * view;

    if (m_grid) m_grid->render(m_program, vp);
    if (m_statusPanel) m_statusPanel->render(m_program, vp);
    if (m_clockPanel) m_clockPanel->render(m_program, vp);
    if (m_monitorPanel) m_monitorPanel->render(m_program, vp);
}

SceneManager::~SceneManager() = default;

void SceneManager::shutdown() {
    if (m_monitorPanel) m_monitorPanel->shutdown();
    if (m_clockPanel) m_clockPanel->shutdown();
    if (m_statusPanel) m_statusPanel->shutdown();
    if (m_grid) m_grid->shutdown();
    
    if (bgfx::isValid(m_program)) {
        bgfx::destroy(m_program);
        m_program = BGFX_INVALID_HANDLE;
    }
}

} // namespace xros
