#version 450
layout(triangles, equal_spacing, ccw) in;
layout(location = 0) in vec2 tp[];
layout(xfb_buffer = 0, xfb_offset = 0, xfb_stride = 16, location = 1) out vec4 cap;
void main() {
  vec2 p = gl_TessCoord.x * tp[0] + gl_TessCoord.y * tp[1] + gl_TessCoord.z * tp[2];
  gl_Position = vec4(p, 0.0, 1.0);
  cap = vec4(p, gl_TessCoord.xy);
}
