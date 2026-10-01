#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

out vec4 FragColour;

struct Material
{
	vec3 ambient;
	vec3 diffuse;
	vec3 specular;
	float shininess;
};

struct Light
{
	vec3 position;
	vec3 ambient;
	vec3 diffuse;
	vec3 specular;
};

uniform sampler2D tex;
uniform Material material;
uniform Light light;
uniform vec3 viewPos;

void main()
{
	vec4 texel = texture(tex, TexCoord);

	vec3 norm     = normalize(Normal);
	vec3 lightDir = normalize(light.position - FragPos);
	vec3 viewDir  = normalize(viewPos - FragPos);

	// ambient: light's ambient intensity x material's ambient colour
	vec3 ambient = light.ambient * material.ambient;

	// diffuse: same angle-based falloff as before
	float diff = max(dot(norm, lightDir), 0.0);
	vec3 diffuse = light.diffuse * (diff * material.diffuse);

	// specular: highlight colour now comes from the material
	vec3 reflectDir = reflect(-lightDir, norm);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
	vec3 specular = light.specular * (spec * material.specular);

	// the texture tints the surface colour (ambient + diffuse); the highlight is left untextured
	vec3 result = (ambient + diffuse) * texel.rgb + specular;
	FragColour = vec4(result, texel.a);
}