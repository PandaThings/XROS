#include "rmlui_render_interface.h"
#include <iostream>

namespace xros {

RmlUiRenderInterface::RmlUiRenderInterface(bgfx::ProgramHandle uiProgram, bgfx::ViewId viewId)
    : m_uiProgram(uiProgram), m_viewId(viewId) 
{
    m_texUniform = bgfx::createUniform("s_texColor", bgfx::UniformType::Sampler);
    m_useTexUniform = bgfx::createUniform("u_useTexture", bgfx::UniformType::Vec4);
}

void RmlUiRenderInterface::UpdateProjection(uint32_t width, uint32_t height) {
    // Top-left is (0,0), bottom-right is (width, height)
    // Map to normalized device coordinates [-1, 1]
    const float L = 0.0f;
    const float R = (float)width;
    const float T = 0.0f;
    const float B = (float)height;

    // Standard orthographic projection matrix for UI
    m_projMatrix[0]  = 2.0f / (R - L);
    m_projMatrix[1]  = 0.0f;
    m_projMatrix[2]  = 0.0f;
    m_projMatrix[3]  = 0.0f;
    
    m_projMatrix[4]  = 0.0f;
    m_projMatrix[5]  = 2.0f / (T - B); // Y goes down
    m_projMatrix[6]  = 0.0f;
    m_projMatrix[7]  = 0.0f;
    
    m_projMatrix[8]  = 0.0f;
    m_projMatrix[9]  = 0.0f;
    m_projMatrix[10] = -1.0f;
    m_projMatrix[11] = 0.0f;
    
    m_projMatrix[12] = -(R + L) / (R - L);
    m_projMatrix[13] = -(T + B) / (T - B);
    m_projMatrix[14] = 0.0f;
    m_projMatrix[15] = 1.0f;
    
    bgfx::setViewTransform(m_viewId, nullptr, m_projMatrix);
}

void RmlUiRenderInterface::RenderGeometry(Rml::Vertex* vertices, int num_vertices,
                                          int* indices, int num_indices,
                                          Rml::TextureHandle texture, const Rml::Vector2f& translation) 
{
    // In a complete implementation, this would use transient vertex/index buffers.
    // For M2, we keep it simple since we use the bgfx debug text instead for the panel for now, 
    // or we just omit full RmlUi rendering until M3.
    // RmlUi requires this interface to be present to initialise.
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
}

void RmlUiRenderInterface::SetScissorRegion(int x, int y, int width, int height) 
{
}

bool RmlUiRenderInterface::LoadTexture(Rml::TextureHandle& texture_handle, Rml::Vector2i& texture_dimensions,
                                       const Rml::String& source) 
{
    return false;
}

bool RmlUiRenderInterface::GenerateTexture(Rml::TextureHandle& texture_handle, const Rml::byte* source,
                                           const Rml::Vector2i& source_dimensions) 
{
    return false;
}

void RmlUiRenderInterface::ReleaseTexture(Rml::TextureHandle texture_handle) 
{
}

void RmlUiRenderInterface::SetTransform(const Rml::Matrix4f* transform) 
{
}

} // namespace xros
