// XROS Camera Background Fragment Shader
// Samples the live camera texture and outputs it fullscreen.
$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_camTex, 0);

void main() {
    gl_FragColor = texture2D(s_camTex, v_texcoord0);
}
