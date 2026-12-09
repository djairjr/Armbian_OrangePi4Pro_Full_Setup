#version 450
layout(location=0) out vec4 c;
void main(){ c = gl_FrontFacing ? vec4(1,0,0,1) : vec4(0,1,0,1); }
