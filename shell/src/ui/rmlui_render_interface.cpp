#include "rmlui_render_interface.h"
#include <iostream>
#include <cstring>
#include <bx/math.h>

namespace xros {

RmlUiRenderInterface::RmlUiRenderInterface(bgfx::ProgramHandle uiProgram, bgfx::ViewId viewId)
    : m_uiProgram(uiProgram), m_viewId(viewId) 
{
    m_texUniform = bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);
    m_useTexUniform = bgfx::createUniform("u_useTexture", bgfx::UniformType::Vec4);
}

void RmlUiRenderInterface::UpdateProjection(uint32_t width, uint32_t height) {
    float view[16];
    bx::mtxIdentity(view);
    
    float proj[16];
    bx::mtxOrtho(proj, 0.0f, (float)width, (float)height, 0.0f, 0.0f, 1000.0f, 0.0f, bgfx::getCaps()->homogeneousDepth);
    
    bgfx::setViewTransform(m_viewId, view, proj);
}

bgfx::VertexLayout RmlUiRenderInterface::s_vertexLayout;

void RmlUiRenderInterface::initVertexLayout() {
    s_vertexLayout.begin()
        .add(bgfx::Attrib::Position,  2, bgfx::AttribType::Float)
        .add(bgfx::Attrib::Color0,    4, bgfx::AttribType::Uint8, true)
        .add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
        .end();
}

void RmlUiRenderInterface::RenderGeometry(Rml::Vertex* vertices, int num_vertices,
                                          int* indices, int num_indices,
                                          Rml::TextureHandle texture, const Rml::Vector2f& translation) 
{
    if (bgfx::getAvailTransientVertexBuffer(num_vertices, s_vertexLayout) < (uint32_t)num_vertices ||
        bgfx::getAvailTransientIndexBuffer(num_indices) < (uint32_t)num_indices) {
        return;
    }

    bgfx::TransientVertexBuffer tvb;
    bgfx::allocTransientVertexBuffer(&tvb, num_vertices, s_vertexLayout);
    std::memcpy(tvb.data, vertices, num_vertices * sizeof(Rml::Vertex));

    bgfx::TransientIndexBuffer tib;
    bgfx::allocTransientIndexBuffer(&tib, num_indices, true); // true for 32-bit indices
    std::memcpy(tib.data, indices, num_indices * sizeof(int));

    // Translation matrix
    float mtx[16];
    bx::mtxTranslate(mtx, translation.x, translation.y, 0.0f);
    bgfx::setTransform(mtx);

    bgfx::setVertexBuffer(0, &tvb);
    bgfx::setIndexBuffer(&tib);

    uint64_t state = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A | BGFX_STATE_BLEND_ALPHA;

    if (texture != 0) {
        bgfx::setTexture(0, m_texUniform, bgfx::TextureHandle{(uint16_t)texture});
        float useTex[4] = {1.0f, 0.0f, 0.0f, 0.0f};
        bgfx::setUniform(m_useTexUniform, useTex);
    } else {
        float useTex[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        bgfx::setUniform(m_useTexUniform, useTex);
    }

    bgfx::setState(state);
    bgfx::submit(m_viewId, m_uiProgram);
}

Rml::CompiledGeometryHandle RmlUiRenderInterface::CompileGeometry(Rml::Vertex* vertices, int num_vertices,
                                                                  int* indices, int num_indices,
                                                                  Rml::TextureHandle texture) 
{
    return (Rml::CompiledGeometryHandle)0;
}

void RmlUiRenderInterface::RenderCompiledGeometry(Rml::CompiledGeometryHandle geometry,
                                                  const Rml::Vector2f& translation) 
{
}

void RmlUiRenderInterface::ReleaseCompiledGeometry(Rml::CompiledGeometryHandle geometry) 
{
}

void RmlUiRenderInterface::EnableScissorRegion(bool enable) 
{
    if (!enable) {
        bgfx::setViewScissor(m_viewId, 0, 0, 0, 0); // reset
    }
}

void RmlUiRenderInterface::SetScissorRegion(int x, int y, int width, int height) 
{
    bgfx::setViewScissor(m_viewId, x, y, width, height);
}

bool RmlUiRenderInterface::LoadTexture(Rml::TextureHandle& texture_handle, Rml::Vector2i& texture_dimensions,
                                       const Rml::String& source) 
{
    return false;
}

bool RmlUiRenderInterface::GenerateTexture(Rml::TextureHandle& texture_handle, const Rml::byte* source,
                                           const Rml::Vector2i& source_dimensions) 
{
    const bgfx::Memory* mem = bgfx::copy(source, source_dimensions.x * source_dimensions.y * 4);
    bgfx::TextureHandle handle = bgfx::createTexture2D(
        (uint16_t)source_dimensions.x,
        (uint16_t)source_dimensions.y,
        false,
        1,
        bgfx::TextureFormat::RGBA8,
        BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT,
        mem
    );
    if (!bgfx::isValid(handle)) return false;
    texture_handle = (Rml::TextureHandle)handle.idx;
    return true;
}

void RmlUiRenderInterface::ReleaseTexture(Rml::TextureHandle texture_handle) 
{
    if (texture_handle != 0) {
        bgfx::TextureHandle handle{(uint16_t)texture_handle};
        if (bgfx::isValid(handle)) {
            bgfx::destroy(handle);
        }
    }
}

void RmlUiRenderInterface::SetTransform(const Rml::Matrix4f* transform) 
{
}

} // namespace xros
