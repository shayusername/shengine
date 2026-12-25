#version 330 core
in vec2 TexCoord;

out vec4 FragColour;

uniform vec3 outlineColour;
uniform sampler2D diffuseMap;
uniform float alphaCutoff; // 0 keeps every fragment

void main()
{
	// cut-out materials have holes, and the outline has to follow them
	if (texture(diffuseMap, TexCoord).a < alphaCutoff) discard;

	FragColour = vec4(outlineColour, 1.0);
}
