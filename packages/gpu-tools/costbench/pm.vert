#version 450
void main() {
  int tri = gl_VertexIndex / 3, c = gl_VertexIndex % 3;
  float cx = float(tri % 512), cy = float(tri / 512);
  vec2 o[3] = vec2[](vec2(0.1, 0.1), vec2(0.9, 0.1), vec2(0.1, 0.9));
  vec2 p = (vec2(cx, cy) + o[c]) / 512.0 * 2.0 - 1.0;
  gl_Position = vec4(p, 0.5, 1.0);
}
