#include "spatial_panel.h"
#include "render/render_manager.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace xros {

struct PosColorVertex {
    float x, y, z;
    uint32_t abgr;
    static void init(bgfx::VertexLayout& layout) {
        layout.begin()
              .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
              .add(bgfx::Attrib::Color0,   4, bgfx::AttribType::Uint8, true)
              .end();
    }
};

bool SpatialPanel::init(float width, float height) {
    m_width = width;
    m_height = height;

    bgfx::VertexLayout layout;
    PosColorVertex::init(layout);

    float hw = width / 2.0f;
    float hh = height / 2.0f;
    uint32_t color = 0xcc222222; // semi-transparent dark gray

    PosColorVertex vertices[] = {
        {-hw, -hh, 0.0f, color},
        { hw, -hh, 0.0f, color},
        { hw,  hh, 0.0f, color},
        {-hw,  hh, 0.0f, color}
    };

    uint16_t indices[] = { 0, 1, 2, 0, 2, 3 };

    m_vbh = bgfx::createVertexBuffer(bgfx::makeRef(vertices, sizeof(vertices)), layout);
    m_ibh = bgfx::createIndexBuffer(bgfx::makeRef(indices, sizeof(indices)));

    return true;
}

void SpatialPanel::setTransform(const glm::vec3& pos, const glm::vec3& eulerDegrees, const glm::vec3& scale) {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
    m = glm::rotate(m, glm::radians(eulerDegrees.y), glm::vec3(0,1,0));
    m = glm::rotate(m, glm::radians(eulerDegrees.x), glm::vec3(1,0,0));
    m = glm::rotate(m, glm::radians(eulerDegrees.z), glm::vec3(0,0,1));
    m = glm::scale(m, scale);
    m_model = m;
}

void SpatialPanel::render(bgfx::ProgramHandle program, const glm::mat4& viewProj) {
    if (!bgfx::isValid(m_vbh) || !bgfx::isValid(m_ibh)) return;

    bgfx::setTransform(glm::value_ptr(m_model));
    bgfx::setVertexBuffer(0, m_vbh);
    bgfx::setIndexBuffer(m_ibh);

    // Alpha blend state
    uint64_t state = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z |
                     BGFX_STATE_DEPTH_TEST_LESS |
                     BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA);
    bgfx::setState(state);
    bgfx::submit(RenderManager::VIEW_3D, program);

    // ─────────────────────────────────────────────────────────────────────
    // Note: The old bgfx ASCII UI was removed from here.
    // XROS Home UI is now handled by UIManager / RmlUi.
    // ─────────────────────────────────────────────────────────────────────
    // bgfx::dbgTextClear(); // Let UIManager or RenderManager handle this
}

void SpatialPanel::shutdown() {
    if (bgfx::isValid(m_ibh)) { bgfx::destroy(m_ibh); m_ibh = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_vbh)) { bgfx::destroy(m_vbh); m_vbh = BGFX_INVALID_HANDLE; }
}

} // namespace xros
