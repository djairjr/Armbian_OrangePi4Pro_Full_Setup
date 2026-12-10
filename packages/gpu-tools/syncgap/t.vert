#version 450
layout(set = 0, binding = 0) readonly buffer B { uint v[]; } b;
void main() {
   vec2 p = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2));
   float s = (b.v[0] != 0u) ? 1.0 : 0.0;
   gl_Position = vec4((p * 2.0 - 1.0) * s, 0.0, 1.0);
}
