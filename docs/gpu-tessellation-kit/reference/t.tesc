#version 450
#ifdef ISO
layout(vertices=4) out;
#elif defined(TRI)
layout(vertices=3) out;
#else
layout(vertices=4) out;
#endif
layout(push_constant) uniform PC { vec4 outer; vec2 inner; } pc;
layout(location=0) in vec2 p[];
layout(location=0) out vec2 q[];
void main(){
  q[gl_InvocationID] = p[gl_InvocationID];
  if (gl_InvocationID == 0) {
    gl_TessLevelOuter[0] = pc.outer.x; gl_TessLevelOuter[1] = pc.outer.y;
#if !defined(ISO)
    gl_TessLevelOuter[2] = pc.outer.z;
#endif
#if !defined(TRI) && !defined(ISO)
    gl_TessLevelOuter[3] = pc.outer.w;
#endif
#ifndef ISO
    gl_TessLevelInner[0] = pc.inner.x;
#endif
#if !defined(TRI) && !defined(ISO)
    gl_TessLevelInner[1] = pc.inner.y;
#endif
  }
}
