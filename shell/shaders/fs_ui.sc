// XROS UI Fragment Shader (RmlUi / 2D overlay)
// Samples texture if available; falls back to vertex colour.
$input v_color0, v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_texColor, 0);
uniform vec4 u_useTexture; // x==1 → use texture

void main() {
    if (u_useTexture.x > 0.5) {
        vec4 texel = texture2D(s_texColor, v_texcoord0);
        gl_FragColor = v_color0 * texel;
    } else {
        gl_FragColor = v_color0;
    }
}
