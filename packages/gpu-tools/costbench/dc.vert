#version 450
void main() {
  vec2 p[6] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1));
  float z = 0.05 + 0.9 * float(gl_InstanceIndex) / 40.0;
  gl_Position = vec4(p[gl_VertexIndex], z, 1.0);
}
