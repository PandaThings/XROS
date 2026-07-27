#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// SpatialPanel — a floating UI panel in 3D space
// ─────────────────────────────────────────────────────────────────────────────
// Renders a quad at a configurable 3D position.
// Content is drawn via bgfx debug text for M2; full RmlUi surface in M3.
// ─────────────────────────────────────────────────────────────────────────────

#include <bgfx/bgfx.h>
#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace xros {

class SpatialPanel {
public:
    SpatialPanel()  = default;
    ~SpatialPanel() = default;

    bool init(float width = 1.8f, float height = 1.2f);

    // Position the panel in world space.
    void setTransform(const glm::vec3& pos,
                      const glm::vec3& eulerDegrees = {0,0,0},
                      const glm::vec3& scale        = {1,1,1});

    // Update displayable content lines.
    void setLines(const std::vector<std::string>& lines) { m_lines = lines; }

    void render(bgfx::ProgramHandle program, const glm::mat4& viewProj);
    void shutdown();

private:
    bgfx::VertexBufferHandle m_vbh     = BGFX_INVALID_HANDLE;
    bgfx::IndexBufferHandle  m_ibh     = BGFX_INVALID_HANDLE;
    glm::mat4                m_model   = glm::mat4(1.0f);
    float                    m_width   = 1.8f;
    float                    m_height  = 1.2f;
    std::vector<std::string> m_lines;
};

} // namespace xros
