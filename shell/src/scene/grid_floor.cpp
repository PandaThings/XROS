#include "grid_floor.h"
#include "render/render_manager.h"
#include <vector>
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

bool GridFloor::init() {
    bgfx::VertexLayout layout;
    PosColorVertex::init(layout);

    std::vector<PosColorVertex> vertices;
    std::vector<uint16_t>       indices;

    const int   gridSize  = 20;
    const float step      = 1.0f;
    const float half      = (float)gridSize / 2.0f;
    const uint32_t color  = 0x44888888; // subtle gray

    uint16_t idx = 0;
    // Lines along Z
    for (int i = 0; i <= gridSize; ++i) {
        float x = -half + (float)i * step;
        vertices.push_back({x, 0.0f, -half, color});
        vertices.push_back({x, 0.0f,  half, color});
        indices.push_back(idx++); indices.push_back(idx++);
    }
    // Lines along X
    for (int i = 0; i <= gridSize; ++i) {
        float z = -half + (float)i * step;
        vertices.push_back({-half, 0.0f, z, color});
        vertices.push_back({ half, 0.0f, z, color});
        indices.push_back(idx++); indices.push_back(idx++);
    }

    m_vbh = bgfx::createVertexBuffer(bgfx::makeRef(vertices.data(), vertices.size() * sizeof(PosColorVertex)), layout);
    m_ibh = bgfx::createIndexBuffer(bgfx::makeRef(indices.data(), indices.size() * sizeof(uint16_t)));
    m_lineCount = (uint32_t)(indices.size() / 2);

    return true;
}

void GridFloor::render(bgfx::ProgramHandle program, const glm::mat4& viewProj) {
    if (!bgfx::isValid(m_vbh) || !bgfx::isValid(m_ibh)) return;

    bgfx::setTransform(glm::value_ptr(glm::mat4(1.0f))); // identity
    bgfx::setVertexBuffer(0, m_vbh);
    bgfx::setIndexBuffer(m_ibh);
    
    // Draw lines
    bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_WRITE_Z | 
                   BGFX_STATE_DEPTH_TEST_LESS | BGFX_STATE_PT_LINES);
    
    // Pass ViewProj matrix via bgfx matrix stack (u_modelViewProj)
    bgfx::submit(RenderManager::VIEW_3D, program);
}

void GridFloor::shutdown() {
    if (bgfx::isValid(m_ibh)) { bgfx::destroy(m_ibh); m_ibh = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_vbh)) { bgfx::destroy(m_vbh); m_vbh = BGFX_INVALID_HANDLE; }
}

} // namespace xros
