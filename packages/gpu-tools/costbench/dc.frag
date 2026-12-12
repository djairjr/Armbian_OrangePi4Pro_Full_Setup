#version 450
layout(location = 0) out vec4 o;
void main() {
  float a = gl_FragCoord.x * 0.01, b = gl_FragCoord.y * 0.01;
  for (int i = 0; i < 48; i++) { a = sin(a + b) * 1.3 + 0.1; b = cos(b - a) * 1.1 + 0.2; }
  o = vec4(a, b, a * b, 1.0);
}
