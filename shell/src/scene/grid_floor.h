#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// GridFloor — lightweight reference floor geometry
// ─────────────────────────────────────────────────────────────────────────────
// Renders a 20×20 unit grid at Y=0 using low-poly line geometry.
// Designed for minimal draw calls: one VBO, one draw call.
// ─────────────────────────────────────────────────────────────────────────────

#include <bgfx/bgfx.h>
#include <glm/glm.hpp>

namespace xros {

class GridFloor {
public:
    GridFloor()  = default;
    ~GridFloor() = default;

    bool init();
    void render(bgfx::ProgramHandle program, const glm::mat4& viewProj);
    void shutdown();

private:
    bgfx::VertexBufferHandle m_vbh = BGFX_INVALID_HANDLE;
    bgfx::IndexBufferHandle  m_ibh = BGFX_INVALID_HANDLE;
    uint32_t                 m_lineCount = 0;
};

} // namespace xros
