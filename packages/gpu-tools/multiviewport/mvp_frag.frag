#version 450
layout(location=0) flat in int vp;
layout(location=0) out vec4 o;
void main(){
  /* the colour tells which viewport the primitive went to; a gradient shows the transform */
  vec3 c = vp == 0 ? vec3(1,0,0) : vp == 1 ? vec3(0,1,0) : vp == 2 ? vec3(0,0,1) : vec3(1,1,0);
  o = vec4(c * (0.4 + 0.6 * gl_FragCoord.y / 128.0), 1.0);
}
