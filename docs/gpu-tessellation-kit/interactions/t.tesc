#version 450
layout(vertices = 3) out;
layout(push_constant) uniform P { float level; } pc;
layout(location = 0) in vec2 vp[];
layout(location = 0) out vec2 tp[];
void main() {
  tp[gl_InvocationID] = vp[gl_InvocationID];
  if (gl_InvocationID == 0) {
    gl_TessLevelOuter[0] = pc.level; gl_TessLevelOuter[1] = pc.level; gl_TessLevelOuter[2] = pc.level;
    gl_TessLevelInner[0] = pc.level;
  }
}
