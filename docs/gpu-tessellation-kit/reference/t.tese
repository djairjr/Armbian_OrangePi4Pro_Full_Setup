#version 450
#ifndef SPACING
#define SPACING equal_spacing
#endif
#ifdef ISO
layout(isolines, SPACING) in;
#elif defined(TRI)
layout(triangles, SPACING, cw) in;
#else
layout(quads, SPACING, cw) in;
#endif
layout(location=0) in vec2 q[];
layout(location=0) out vec3 col;
void main(){
  vec3 t = gl_TessCoord;
  vec2 P;
#ifdef TRI
  P = q[0]*t.x + q[1]*t.y + q[2]*t.z; col = t;
#elif defined(DISK)
  /* quad -> disk: u around, v radius */
  float a = 6.2831853*t.x; float r = 0.8*t.y; P = r*vec2(cos(a), sin(a)); col = vec3(t.x, t.y, 1.0-t.y);
#elif defined(ISO)
  vec2 a = mix(q[0], q[1], t.y); vec2 b = mix(q[3], q[2], t.y);
  float w = sin(6.2831853*t.x*1.0)*0.15;
  P = mix(a, b, t.x) + vec2(0.0, w); col = vec3(t.x, t.y, 0.3);
#else
  vec2 a = mix(q[0], q[1], t.x); vec2 b = mix(q[3], q[2], t.x);
  P = mix(a, b, t.y); col = vec3(t.x, t.y, 0.5);
#endif
  gl_Position = vec4(P, 0.0, 1.0);
}
