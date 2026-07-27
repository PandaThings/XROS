// XROS Basic Vertex Shader
// Transforms 3D geometry with the MVP matrix and passes vertex color.
$input  a_position, a_color0
$output v_color0

#include <bgfx_shader.sh>

void main() {
    gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0));
    v_color0    = a_color0;
}
