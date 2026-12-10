#version 450
layout(location=0) flat out int vp;
void main(){
  /* a triangle covering the whole viewport (NDC -1..1): vertices (-1,-1) (3,-1) (-1,3) */
  vec2 p = vec2((gl_VertexIndex == 1) ? 3.0 : -1.0, (gl_VertexIndex == 2) ? 3.0 : -1.0);
  gl_Position = vec4(p, 0.0, 1.0);

  vp = gl_InstanceIndex;
}
