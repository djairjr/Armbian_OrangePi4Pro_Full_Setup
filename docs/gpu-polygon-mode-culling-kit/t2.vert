#version 460
layout(location=0) in vec2 p;
layout(location=0) flat out int did;
void main(){ gl_Position = vec4(p,0,1); did = gl_DrawID; }
