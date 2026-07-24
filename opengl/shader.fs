#version 330 core
out vec4 fragCol;
in vec3 col;
in vec2 tex;

uniform sampler2D texture1;
uniform sampler2D texture2;

void main() 
{ 
	fragCol =  mix(texture(texture1, tex), texture(texture2, tex), 0.2f);
}