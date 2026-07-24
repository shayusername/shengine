#version 330 core
out vec4 fragCol;
in vec3 col;
in vec2 tex;

uniform sampler2D t;

void main() 
{ 
	fragCol =  texture(t, tex) * vec4(col, 1.f);
}