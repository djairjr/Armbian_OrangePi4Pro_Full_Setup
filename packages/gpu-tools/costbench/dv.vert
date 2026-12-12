#version 450
void main() {
  vec2 p[6] = vec2[](vec2(-1,-1), vec2(1,-1), vec2(1,1), vec2(-1,-1), vec2(1,1), vec2(-1,1));
  gl_Position = vec4(p[gl_VertexIndex], 2.0, 1.0);
}
