#include "scene_manager.h"
#include "grid_floor.h"
#include "spatial_panel.h"
#include <iostream>
#include <glm/gtc/type_ptr.hpp>

#include "vs_basic.spirv.h"
#include "fs_basic.spirv.h"
#include "vs_basic.glsl.h"
#include "fs_basic.glsl.h"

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

    m_statusPanel = std::make_unique<SpatialPanel>();
    if (!m_statusPanel->init()) return false;

    // Place the status panel floating in front of the origin
    m_statusPanel->setTransform(glm::vec3(0.0f, 1.2f, 0.0f));

    return true;
}

void SceneManager::update(float dt) {
    // Basic idle animation could go here
}

void SceneManager::render(const glm::mat4& view, const glm::mat4& proj) {
    bgfx::setViewTransform(RenderManager::VIEW_3D, glm::value_ptr(view), glm::value_ptr(proj));

    // viewProj matrix used by the shaders
    glm::mat4 vp = proj * view;

    if (m_grid) m_grid->render(m_program, vp);
    if (m_statusPanel) m_statusPanel->render(m_program, vp);
}

SceneManager::~SceneManager() = default;

void SceneManager::shutdown() {
    if (m_statusPanel) m_statusPanel->shutdown();
    if (m_grid) m_grid->shutdown();
    
    if (bgfx::isValid(m_program)) {
        bgfx::destroy(m_program);
        m_program = BGFX_INVALID_HANDLE;
    }
}

} // namespace xros
