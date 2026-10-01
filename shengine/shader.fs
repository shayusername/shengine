#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColour;

uniform sampler2D tex;
uniform vec4 colour;
uniform float shininess;

uniform vec3 viewPos;
uniform vec3 lightPos;
uniform vec3 lightColour;
uniform float ambientStrength;
uniform float specularStrength;

void main()
{
	vec4 base = texture(tex, TexCoord) * colour;

	// all three must be unit vectors for the dot products to mean "cosine of the angle"
	vec3 norm     = normalize(Normal);
	vec3 lightDir = normalize(lightPos - FragPos);	// fragment -> light
	vec3 viewDir  = normalize(viewPos - FragPos);	// fragment -> camera

	// ambient: constant background light
	vec3 ambient = ambientStrength * lightColour;

	// diffuse: 1 when facing the light, 0 at 90 degrees, clamped so back-faces don't go negative
	float diff = max(dot(norm, lightDir), 0.0);
	vec3 diffuse = diff * lightColour;

	// specular: how closely the mirror-reflection of the light lines up with the camera
	vec3 reflectDir = reflect(-lightDir, norm);		// reflect() wants light -> fragment, so negate
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
	vec3 specular = specularStrength * spec * lightColour;

	vec3 result = (ambient + diffuse + specular) * base.rgb;
	FragColour = vec4(result, base.a);
}