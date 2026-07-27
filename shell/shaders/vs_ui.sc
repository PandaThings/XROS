// XROS UI Vertex Shader (RmlUi / 2D overlay)
// Transforms 2D vertices for the UI render pass.
$input  a_position, a_color0, a_texcoord0
$output v_color0, v_texcoord0

#include <bgfx_shader.sh>

uniform mat4 u_uiProjection;

void main() {
    gl_Position  = mul(u_uiProjection, vec4(a_position.xy, 0.0, 1.0));
    v_color0     = a_color0;
    v_texcoord0  = a_texcoord0;
}
