#version 330 core
out vec4 fragCol;
in vec3 col;

void main() 
{ 
	fragCol = vec4(col, 1.0f); 
}