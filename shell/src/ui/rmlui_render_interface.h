#pragma once
// ─────────────────────────────────────────────────────────────────────────────
// RmlUiRenderInterface — bgfx rendering backend for RmlUi
// ─────────────────────────────────────────────────────────────────────────────
// Translates RmlUi draw commands into bgfx draw calls.
// ─────────────────────────────────────────────────────────────────────────────

#include <RmlUi/Core/RenderInterface.h>
#include <bgfx/bgfx.h>
#include <vector>

namespace xros {

class RmlUiRenderInterface : public Rml::RenderInterface {
public:
    RmlUiRenderInterface(bgfx::ProgramHandle uiProgram, bgfx::ViewId viewId);
    virtual ~RmlUiRenderInterface() = default;

    // Rml::RenderInterface overrides
    void RenderGeometry(Rml::Vertex* vertices, int num_vertices,
                        int* indices, int num_indices,
                        Rml::TextureHandle texture, const Rml::Vector2f& translation) override;

    Rml::CompiledGeometryHandle CompileGeometry(Rml::Vertex* vertices, int num_vertices,
                                                int* indices, int num_indices,
                                                Rml::TextureHandle texture) override;

    void RenderCompiledGeometry(Rml::CompiledGeometryHandle geometry,
                                const Rml::Vector2f& translation) override;

    void ReleaseCompiledGeometry(Rml::CompiledGeometryHandle geometry) override;

    void EnableScissorRegion(bool enable) override;
    void SetScissorRegion(int x, int y, int width, int height) override;

    bool LoadTexture(Rml::TextureHandle& texture_handle, Rml::Vector2i& texture_dimensions,
                     const Rml::String& source) override;

    bool GenerateTexture(Rml::TextureHandle& texture_handle, const Rml::byte* source,
                         const Rml::Vector2i& source_dimensions) override;

    void ReleaseTexture(Rml::TextureHandle texture_handle) override;

    void SetTransform(const Rml::Matrix4f* transform) override;

    // Called once per frame to set up projection
    void UpdateProjection(uint32_t width, uint32_t height);

    static void initVertexLayout();
    static bgfx::VertexLayout s_vertexLayout;

private:
    bgfx::ProgramHandle m_uiProgram;
    bgfx::ViewId        m_viewId;
    bgfx::UniformHandle m_texUniform;
    bgfx::UniformHandle m_useTexUniform;
    
    // Default projection matrix (orthographic)
    float m_projMatrix[16];
};

} // namespace xros
