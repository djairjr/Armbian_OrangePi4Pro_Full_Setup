#version 450
layout(vertices=3) out;
layout(location=0) in vec2 p[];
layout(location=0) out vec2 q[];
void main(){
  q[gl_InvocationID] = p[gl_InvocationID];
  if (gl_InvocationID == 0) {
    float l = 64.0;
    gl_TessLevelOuter[0] = l; gl_TessLevelOuter[1] = l; gl_TessLevelOuter[2] = l;
    gl_TessLevelInner[0] = l;
  }
}
