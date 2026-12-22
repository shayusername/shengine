#version 330 core
in vec2 TexCoords;

out vec4 FragColour;

uniform sampler2D text;
uniform vec4 textColour;

void main()
{
	float coverage = texture(text, TexCoords).r;
	FragColour = vec4(textColour.rgb, textColour.a * coverage);
}