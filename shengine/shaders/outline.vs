#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 2) in vec2 aTexCoord;

out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform vec2 offset; // how far to shift the shape on screen, in normalised device coordinates

// the mask must land on exactly the same depths as the object drawn by shader.vs
invariant gl_Position;

void main()
{
	TexCoord = aTexCoord;

	vec4 worldPos = model * vec4(aPos, 1.0);
	gl_Position = proj * view * worldPos;

	// multiplied by w so the perspective divide leaves the shift the same size at any distance
	gl_Position.xy += offset * gl_Position.w;
}
