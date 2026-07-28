#include "spatial_panel.h"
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
    bgfx::submit(0, program);

    // ─────────────────────────────────────────────────────────────────────
    // XROS HOME UI  (bgfx debug-text; replaced by RmlUi in M3)
    // Colours: 0x0f=white 0x0b=cyan 0x0e=yellow 0x08=dark-grey 0x0a=green
    // ─────────────────────────────────────────────────────────────────────
    bgfx::dbgTextClear();

    // ── TOP BAR ──────────────────────────────────────────────────────────
    bgfx::dbgTextPrintf(0, 0, 0x08, "%-80s", ""); // fill row dark
    bgfx::dbgTextPrintf(2, 0, 0x0b, "XROS");
    bgfx::dbgTextPrintf(7, 0, 0x08, "|  Spatial OS  |");
    for (const auto& line : m_lines) {   // clock / status injected externally
        bgfx::dbgTextPrintf(60, 0, 0x0f, "%s", line.c_str());
        break; // only first line goes to top bar
    }

    // ── LOGO BLOCK ───────────────────────────────────────────────────────
    bgfx::dbgTextPrintf(3,  2, 0x08, "+---------------------------+");
    bgfx::dbgTextPrintf(3,  3, 0x08, "|                           |");
    bgfx::dbgTextPrintf(3,  4, 0x0b, "|    X  R  O  S             |");
    bgfx::dbgTextPrintf(3,  5, 0x08, "|    Spatial Shell  v0.2    |");
    bgfx::dbgTextPrintf(3,  6, 0x08, "|    Milestone  2           |");
    bgfx::dbgTextPrintf(3,  7, 0x08, "|                           |");
    bgfx::dbgTextPrintf(3,  8, 0x08, "+---------------------------+");

    // ── STATUS PANEL ─────────────────────────────────────────────────────
    bgfx::dbgTextPrintf(35, 2, 0x08, "+---------------------------+");
    bgfx::dbgTextPrintf(35, 3, 0x0f, "|   STATUS                  |");
    bgfx::dbgTextPrintf(35, 4, 0x08, "|---------------------------|");
    bgfx::dbgTextPrintf(35, 5, 0x0a, "|  Shell    : RUNNING       |");
    bgfx::dbgTextPrintf(35, 6, 0x0a, "|  Renderer : OpenGL        |");
    bgfx::dbgTextPrintf(35, 7, 0x0e, "|  XR Mode  : SIMULATION    |");
    bgfx::dbgTextPrintf(35, 8, 0x08, "+---------------------------+");

    // ── SETTINGS PANEL ───────────────────────────────────────────────────
    bgfx::dbgTextPrintf(35, 10, 0x08, "+---------------------------+");
    bgfx::dbgTextPrintf(35, 11, 0x0f, "|   QUICK SETTINGS          |");
    bgfx::dbgTextPrintf(35, 12, 0x08, "|---------------------------|");
    bgfx::dbgTextPrintf(35, 13, 0x07, "|  [F1] Toggle Diagnostics  |");
    bgfx::dbgTextPrintf(35, 14, 0x07, "|  [ESC] Exit Shell         |");
    bgfx::dbgTextPrintf(35, 15, 0x08, "|                           |");
    bgfx::dbgTextPrintf(35, 16, 0x08, "+---------------------------+");

    // ── BOTTOM BAR ───────────────────────────────────────────────────────
    bgfx::dbgTextPrintf(0, 18, 0x08, "%-80s", "");
    bgfx::dbgTextPrintf(2, 18, 0x08, "XROS  |  Aquesa Technology  |  Press F1 for diagnostics");
}

void SpatialPanel::shutdown() {
    if (bgfx::isValid(m_ibh)) { bgfx::destroy(m_ibh); m_ibh = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_vbh)) { bgfx::destroy(m_vbh); m_vbh = BGFX_INVALID_HANDLE; }
}

} // namespace xros
