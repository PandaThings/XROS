#include "camera_background.h"
#include "render_manager.h"
#include <iostream>
#include <cstring>

// V4L2 headers
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <bx/math.h>

// Embedded camera shaders
#include "vs_cam.glsl.h"
#include "fs_cam.glsl.h"
#include "vs_cam.spirv.h"
#include "fs_cam.spirv.h"

namespace xros {

// ─── Vertex: vec3 position + vec2 UV ────────────────────────────────────────
// NOTE: position MUST be vec3 to match varying.def.sc which declares:
//       vec3 a_position : POSITION;
// Sending vec2 causes a stride mismatch and nothing renders.
struct CamVertex { float x, y, z, u, v; };

static const CamVertex k_quad[4] = {
    {-1.0f,  1.0f, 0.0f,  0.0f, 0.0f}, // TL
    { 1.0f,  1.0f, 0.0f,  1.0f, 0.0f}, // TR
    {-1.0f, -1.0f, 0.0f,  0.0f, 1.0f}, // BL
    { 1.0f, -1.0f, 0.0f,  1.0f, 1.0f}, // BR
};
static const uint16_t k_indices[6] = {0,1,2, 1,3,2};

// ─────────────────────────────────────────────────────────────────────────────

bool CameraBackground::init(RenderManager& rm, const std::string& /*device*/) {
    m_rm = &rm;

    bool opened = false;
    for (int i = 0; i < 10; i++) {
        std::string devPath = "/dev/video" + std::to_string(i);
        if (openDevice(devPath)) {
            if (initV4L2() && mapBuffers()) {
                opened = true;
                m_activeDevice = devPath;
                std::cout << "CameraBackground: Camera at " << devPath
                          << " (" << m_capWidth << "x" << m_capHeight << ") "
                          << (m_isMjpeg ? "MJPEG" : "YUYV") << "\n";
                break;
            }
            if (m_fd >= 0) { ::close(m_fd); m_fd = -1; }
        }
    }

    if (!opened) {
        m_activeDevice = "None (Simulation)";
        std::cout << "CameraBackground: No camera — black background.\n";
        return false;
    }

    m_rgbaBuffer.resize((size_t)m_capWidth * m_capHeight * 4, 128);

    // RGBA8 texture, updated every frame.
    // CLAMP on both axes: the cover-fit UV transform can push coordinates
    // outside 0..1, and the default REPEAT would wrap the far edge of the
    // frame back into view as a mirrored seam.
    m_texture = bgfx::createTexture2D(
        (uint16_t)m_capWidth, (uint16_t)m_capHeight,
        false, 1,
        bgfx::TextureFormat::RGBA8,
        BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT |
        BGFX_SAMPLER_U_CLAMP   | BGFX_SAMPLER_V_CLAMP);

    if (!bgfx::isValid(m_texture)) {
        std::cerr << "CameraBackground: Texture creation failed.\n";
        return false;
    }

    m_program = rm.loadShaderPair(
        vs_cam_spirv, sizeof(vs_cam_spirv),
        fs_cam_spirv, sizeof(fs_cam_spirv),
        vs_cam_glsl,  sizeof(vs_cam_glsl),
        fs_cam_glsl,  sizeof(fs_cam_glsl),
        "cam_bg");

    if (!bgfx::isValid(m_program)) {
        std::cerr << "CameraBackground: Shader load failed.\n";
        return false;
    }

    m_texUniform = bgfx::createUniform("s_camTex", bgfx::UniformType::Sampler);
    m_uvUniform  = bgfx::createUniform("u_camUV",  bgfx::UniformType::Vec4);

    // vec3 position to match varying.def.sc
    m_layout.begin()
        .add(bgfx::Attrib::Position,  3, bgfx::AttribType::Float)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .end();

    m_vbh = bgfx::createVertexBuffer(bgfx::makeRef(k_quad,   sizeof(k_quad)),    m_layout);
    m_ibh = bgfx::createIndexBuffer( bgfx::makeRef(k_indices, sizeof(k_indices)));

    bgfx::setViewClear(VIEW_BG, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x000000ff, 1.0f, 0);
    bgfx::setViewRect(VIEW_BG, 0, 0, bgfx::BackbufferRatio::Equal);
    bgfx::setViewName(VIEW_BG, "XROS Camera BG");
    bgfx::setViewTransform(VIEW_BG, nullptr, nullptr);

    int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    ::ioctl(m_fd, VIDIOC_STREAMON, &type);
    return true;
}

bool CameraBackground::openDevice(const std::string& device) {
    m_fd = ::open(device.c_str(), O_RDWR | O_NONBLOCK);
    if (m_fd < 0) return false;
    v4l2_capability cap{};
    if (::ioctl(m_fd, VIDIOC_QUERYCAP, &cap) < 0) {
        ::close(m_fd); m_fd = -1;
        return false;
    }

    // cap.capabilities is the union across ALL nodes the driver exposes. A UVC
    // webcam typically registers a capture node plus a metadata node, and the
    // metadata node would pass a check against the union. device_caps is the
    // per-node set, so use it whenever the driver reports it.
    const uint32_t caps = (cap.capabilities & V4L2_CAP_DEVICE_CAPS)
                        ? cap.device_caps
                        : cap.capabilities;

    if (!(caps & V4L2_CAP_VIDEO_CAPTURE) || !(caps & V4L2_CAP_STREAMING)) {
        ::close(m_fd); m_fd = -1;
        return false;
    }
    return true;
}

bool CameraBackground::initV4L2() {
    // ── Try YUYV (progressive, no interlace) ─────────────────────────────────
    v4l2_format fmt{};
    fmt.type                = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width       = 640;
    fmt.fmt.pix.height      = 480;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field       = V4L2_FIELD_NONE;

    int ret = ::ioctl(m_fd, VIDIOC_S_FMT, &fmt);
    if (ret < 0 || fmt.fmt.pix.pixelformat != V4L2_PIX_FMT_YUYV) {
        // Camera rejected YUYV — try MJPEG
        fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_MJPEG;
        fmt.fmt.pix.width       = 640;
        fmt.fmt.pix.height      = 480;
        ret = ::ioctl(m_fd, VIDIOC_S_FMT, &fmt);
        if (ret < 0) {
            std::cerr << "CameraBackground: Cannot set any supported pixel format.\n";
            return false;
        }
        m_isMjpeg = true;
    }

    m_capWidth  = fmt.fmt.pix.width  > 0 ? fmt.fmt.pix.width  : 640;
    m_capHeight = fmt.fmt.pix.height > 0 ? fmt.fmt.pix.height : 480;

    v4l2_requestbuffers req{};
    req.count  = 4;
    req.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;
    if (::ioctl(m_fd, VIDIOC_REQBUFS, &req) < 0) return false;

    // The driver may grant fewer buffers than asked. Mapping a fixed 4 would
    // then QUERYBUF past the end and fail the whole camera init.
    if (req.count < 2) {
        std::cerr << "CameraBackground: Driver granted only " << req.count
                  << " buffers — need at least 2.\n";
        return false;
    }
    m_bufferCount = req.count;
    return true;
}

bool CameraBackground::mapBuffers() {
    m_buffers.resize(m_bufferCount);
    for (uint32_t i = 0; i < m_bufferCount; i++) {
        v4l2_buffer buf{};
        buf.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index  = i;
        if (::ioctl(m_fd, VIDIOC_QUERYBUF, &buf) < 0) return false;
        m_buffers[i].length = buf.length;
        m_buffers[i].start  = ::mmap(nullptr, buf.length,
                                     PROT_READ | PROT_WRITE,
                                     MAP_SHARED, m_fd, buf.m.offset);
        if (m_buffers[i].start == MAP_FAILED) return false;
        if (::ioctl(m_fd, VIDIOC_QBUF, &buf) < 0) return false;
    }
    return true;
}

// ─── YUYV → RGBA conversion ─────────────────────────────────────────────────
void CameraBackground::yuyv_to_rgba(const uint8_t* yuyv, uint8_t* rgba, int w, int h) {
    auto clamp = [](int x) -> uint8_t { return x < 0 ? 0 : x > 255 ? 255 : (uint8_t)x; };
    for (int i = 0; i < w * h / 2; i++) {
        int y0 = yuyv[4*i+0];
        int cb = yuyv[4*i+1] - 128;
        int y1 = yuyv[4*i+2];
        int cr = yuyv[4*i+3] - 128;
        rgba[8*i+0] = clamp(y0 + (int)(1.402f*cr));
        rgba[8*i+1] = clamp(y0 - (int)(0.344f*cb) - (int)(0.714f*cr));
        rgba[8*i+2] = clamp(y0 + (int)(1.772f*cb));
        rgba[8*i+3] = 255;
        rgba[8*i+4] = clamp(y1 + (int)(1.402f*cr));
        rgba[8*i+5] = clamp(y1 - (int)(0.344f*cb) - (int)(0.714f*cr));
        rgba[8*i+6] = clamp(y1 + (int)(1.772f*cb));
        rgba[8*i+7] = 255;
    }
}

// ─── MJPEG → RGBA via minimal JFIF parser ───────────────────────────────────
// The Logitech C270 outputs baseline JFIF MJPEG.
// We use the kernel's V4L2 codec device or soft-decode if possible.
// For now, fill with a grey placeholder and log a warning once.
void CameraBackground::mjpeg_to_rgba(const uint8_t* /*src*/, uint32_t /*bytes*/,
                                      uint8_t* rgba, int w, int h) {
    // NOT a real decode. Announce that loudly once, otherwise the gradient below
    // is indistinguishable from a working-but-washed-out feed and sends you
    // hunting through the GPU path for a capture-side problem.
    if (!m_mjpegWarned) {
        m_mjpegWarned = true;
        std::cerr << "CameraBackground: WARNING — camera negotiated MJPEG and no "
                     "JPEG decoder is implemented. Showing a grey test gradient, "
                     "NOT live video.\n";
    }

    // Soft-fill with a visible grey so user can confirm camera IS being called
    // The real fix is ensuring YUYV format is negotiated (preferred path above)
    uint8_t* p = rgba;
    for (int y = 0; y < h; y++) {
        uint8_t luma = (uint8_t)(80 + (y * 120 / h)); // gradient to confirm render
        for (int x = 0; x < w; x++) {
            *p++ = luma;
            *p++ = luma;
            *p++ = luma;
            *p++ = 255;
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void CameraBackground::update() {
    if (m_fd < 0 || !bgfx::isValid(m_texture)) return;

    v4l2_buffer buf{};
    buf.type   = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    if (::ioctl(m_fd, VIDIOC_DQBUF, &buf) < 0) return;

    const uint8_t* src   = (const uint8_t*)m_buffers[buf.index].start;
    uint32_t       bytes = buf.bytesused;

    if (bytes > 0) {
        m_frameCount++;
        if (m_isMjpeg) {
            mjpeg_to_rgba(src, bytes, m_rgbaBuffer.data(), m_capWidth, m_capHeight);
        } else {
            yuyv_to_rgba(src, m_rgbaBuffer.data(), m_capWidth, m_capHeight);
        }

        const bgfx::Memory* mem = bgfx::copy(
            m_rgbaBuffer.data(),
            (uint32_t)(m_capWidth * m_capHeight * 4));
        bgfx::updateTexture2D(m_texture, 0, 0,
                              0, 0,
                              (uint16_t)m_capWidth, (uint16_t)m_capHeight, mem);
    }

    ::ioctl(m_fd, VIDIOC_QBUF, &buf);
}

std::string CameraBackground::statusString() const {
    if (m_fd < 0) return "No Camera Detected";
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%s (%dx%d %s)",
                  m_activeDevice.c_str(), m_capWidth, m_capHeight,
                  m_isMjpeg ? "MJPEG" : "YUYV");
    return std::string(buf);
}

void CameraBackground::render(uint32_t width, uint32_t height) {
    if (!isActive() || width == 0 || height == 0) return;

    float view[16]; bx::mtxIdentity(view);
    float proj[16]; bx::mtxOrtho(proj, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, 0.0f, bgfx::getCaps()->homogeneousDepth);
    bgfx::setViewTransform(VIEW_BG, view, proj);
    bgfx::setViewRect(VIEW_BG, 0, 0, (uint16_t)width, (uint16_t)height);

    // "Cover" fit: fill the panel completely and crop the overflowing axis,
    // rather than stretching a 4:3 sensor across a 16:9 panel. Stretching is
    // especially wrong for passthrough — the real world would not line up with
    // anything registered against it in the 3D layer.
    const float camAspect  = (float)m_capWidth / (float)m_capHeight;
    const float viewAspect = (float)width      / (float)height;

    float uv[4] = {1.0f, 1.0f, 0.0f, 0.0f}; // xy = scale, zw = offset
    if (viewAspect > camAspect) {
        // Panel is wider than the sensor — keep full width, crop top/bottom.
        uv[1] = camAspect / viewAspect;
        uv[3] = (1.0f - uv[1]) * 0.5f;
    } else if (viewAspect < camAspect) {
        // Panel is taller than the sensor — keep full height, crop the sides.
        uv[0] = viewAspect / camAspect;
        uv[2] = (1.0f - uv[0]) * 0.5f;
    }
    bgfx::setUniform(m_uvUniform, uv);

    bgfx::setVertexBuffer(0, m_vbh);
    bgfx::setIndexBuffer(m_ibh);
    bgfx::setTexture(0, m_texUniform, m_texture);
    bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_DEPTH_TEST_ALWAYS);
    bgfx::submit(VIEW_BG, m_program);
}

void CameraBackground::shutdown() {
    if (m_fd >= 0) {
        int type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        ::ioctl(m_fd, VIDIOC_STREAMOFF, &type);
        for (auto& b : m_buffers)
            if (b.start && b.start != MAP_FAILED)
                ::munmap(b.start, b.length);
        ::close(m_fd);
        m_fd = -1;
    }
    if (bgfx::isValid(m_texture))    { bgfx::destroy(m_texture);    m_texture    = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_program))    { bgfx::destroy(m_program);    m_program    = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_texUniform)) { bgfx::destroy(m_texUniform); m_texUniform = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_uvUniform))  { bgfx::destroy(m_uvUniform);  m_uvUniform  = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_vbh))        { bgfx::destroy(m_vbh);        m_vbh        = BGFX_INVALID_HANDLE; }
    if (bgfx::isValid(m_ibh))        { bgfx::destroy(m_ibh);        m_ibh        = BGFX_INVALID_HANDLE; }
}

CameraBackground::~CameraBackground() { shutdown(); }

} // namespace xros
