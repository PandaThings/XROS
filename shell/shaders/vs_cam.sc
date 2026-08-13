// XROS Camera Background Vertex Shader
// Passes the fullscreen NDC quad straight through.
$input  a_position, a_texcoord0
$output v_texcoord0

#include <bgfx_shader.sh>

// Aspect-correction for the passthrough feed.
//   xy = UV scale, zw = UV offset
// The sensor (typically 4:3) rarely matches the panel (typically 16:9), so the
// host computes a "cover" fit and we crop in UV space instead of stretching.
uniform vec4 u_camUV;

void main() {
    gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0));
    v_texcoord0 = a_texcoord0 * u_camUV.xy + u_camUV.zw;
}
