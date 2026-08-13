#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// CameraBackground — V4L2 USB camera feed rendered as a fullscreen bgfx texture
// ─────────────────────────────────────────────────────────────────────────────

#include <bgfx/bgfx.h>
#include <cstdint>
#include <string>
#include <vector>

namespace xros {

class RenderManager;

class CameraBackground {
public:
    CameraBackground() = default;
    ~CameraBackground();

    bool init(RenderManager& rm, const std::string& device = "/dev/video0");
    void update();
    void render(uint32_t width, uint32_t height);
    void shutdown();

    // Every GPU resource render() touches must be valid. Checking only the fd
    // and the texture let a failed shader load through: init() returns false
    // but the fd is already open, so render() kept submitting draws against an
    // invalid program — silently discarded, no error, black screen.
    bool isActive() const {
        return m_fd >= 0 && bgfx::isValid(m_texture) && bgfx::isValid(m_program);
    }
    std::string statusString() const;
    uint32_t frameCount() const { return m_frameCount; }
    std::string devicePath() const { return m_activeDevice; }

    static constexpr bgfx::ViewId VIEW_BG = 0;

private:
    bool openDevice(const std::string& device);
    bool initV4L2();
    bool mapBuffers();
    void yuyv_to_rgba(const uint8_t* yuyv, uint8_t* rgba, int width, int height);
    void mjpeg_to_rgba(const uint8_t* src, uint32_t bytes, uint8_t* rgba, int width, int height);

    int  m_fd          = -1;
    int  m_capWidth    = 640;
    int  m_capHeight   = 480;
    bool m_isMjpeg     = false;  // true if camera sends MJPEG instead of YUYV
    std::string m_activeDevice = "None";
    uint32_t    m_frameCount   = 0;

    struct MmapBuffer { void* start = nullptr; size_t length = 0; };
    std::vector<MmapBuffer> m_buffers;
    uint32_t                m_bufferCount = 0;  // buffers the driver actually granted
    bool                    m_mjpegWarned = false;

    bgfx::TextureHandle      m_texture    = BGFX_INVALID_HANDLE;
    bgfx::ProgramHandle      m_program    = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle      m_texUniform = BGFX_INVALID_HANDLE;
    bgfx::UniformHandle      m_uvUniform  = BGFX_INVALID_HANDLE;
    bgfx::VertexBufferHandle m_vbh        = BGFX_INVALID_HANDLE;
    bgfx::IndexBufferHandle  m_ibh        = BGFX_INVALID_HANDLE;
    bgfx::VertexLayout       m_layout;

    std::vector<uint8_t> m_rgbaBuffer;
    RenderManager*       m_rm = nullptr;
};

} // namespace xros
