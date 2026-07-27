// XROS Basic Fragment Shader
// Outputs per-vertex color.
$input v_color0

#include <bgfx_shader.sh>

void main() {
    gl_FragColor = v_color0;
}
