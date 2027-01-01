#version 330 core
in vec2 TexCoords;

out vec4 FragColour;

uniform sampler2D image;
uniform int mode; // 0 copy, 1 invert, 2 greyscale, 3 kernel
uniform float strength;
uniform vec2 texelStep;	// distance between kernel samples, in texture coordinates
uniform float kernel[9];

void main()
{
	vec3 original = texture(image, TexCoords).rgb;
	vec3 result = original;

	if (mode == 1)
	{
		result = vec3(1.0) - original;
	}
	else if (mode == 2)
	{
		// the eye is most sensitive to green and least to blue
		result = vec3(dot(original, vec3(0.2126, 0.7152, 0.0722)));
	}
	else if (mode == 3)
	{
		result = vec3(0.0);
		for (int row = 0; row < 3; row++)
		{
			for (int column = 0; column < 3; column++)
			{
				vec2 offset = vec2(column - 1, 1 - row) * texelStep;
				result += texture(image, TexCoords + offset).rgb * kernel[row * 3 + column];
			}
		}
		result = clamp(result, 0.0, 1.0);
	}

	FragColour = vec4(mix(original, result, strength), 1.0);
}