#version 330 core
in vec2 TexCoord;
out vec4 FragColour;

uniform sampler2D tex;
uniform vec4 colour;

void main()
{
	FragColour = texture(tex, TexCoord) * colour;
}