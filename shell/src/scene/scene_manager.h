#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// SceneManager — lightweight scene graph
// ─────────────────────────────────────────────────────────────────────────────

#include "render/render_manager.h"
#include <bgfx/bgfx.h>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "grid_floor.h"
#include "spatial_panel.h"

namespace xros {

class SceneManager {
public:
    SceneManager()  = default;
    ~SceneManager();

    bool init(RenderManager& rm);
    void update(float dt);
    void render(const glm::mat4& view, const glm::mat4& proj);
    void shutdown();

    // Access the status panel so UIManager can update its content.
    SpatialPanel* statusPanel() { return m_statusPanel.get(); }

private:
    bgfx::ProgramHandle        m_program  = BGFX_INVALID_HANDLE;
    std::unique_ptr<GridFloor>    m_grid;
    std::unique_ptr<SpatialPanel> m_statusPanel;
    std::unique_ptr<SpatialPanel> m_clockPanel;
    std::unique_ptr<SpatialPanel> m_monitorPanel;
};

} // namespace xros
