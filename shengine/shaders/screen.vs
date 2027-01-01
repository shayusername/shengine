#version 330 core

uniform vec4 rect; // left, bottom, right, top, from -1 to 1
uniform bool mirrored;

out vec2 TexCoords;

void main()
{
	// the four corners of a triangle strip, made from the vertex number so no buffer is needed
	vec2 corner = vec2(gl_VertexID & 1, gl_VertexID >> 1);
	TexCoords = vec2(mirrored ? 1.0 - corner.x : corner.x, corner.y);
	gl_Position = vec4(mix(rect.xy, rect.zw, corner), 0.0, 1.0);
}