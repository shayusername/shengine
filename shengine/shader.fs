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
	sampler2D diffuseMap;
	sampler2D specularMap;
};

struct Light
{
	vec3 position;
	vec3 ambient;
	vec3 diffuse;
	vec3 specular;
};

uniform Material material;
uniform Light light;
uniform vec3 viewPos;

void main()
{
	vec4 diffuseSample = texture(material.diffuseMap, TexCoord);
	vec3 specularSample = texture(material.specularMap, TexCoord).rgb;

	vec3 norm     = normalize(Normal);
	vec3 lightDir = normalize(light.position - FragPos);
	vec3 viewDir  = normalize(viewPos - FragPos);

	// the diffuse map supplies the surface colour for both ambient and diffuse light
	vec3 ambient = light.ambient * material.ambient * diffuseSample.rgb;

	float diff = max(dot(norm, lightDir), 0.0);
	vec3 diffuse = light.diffuse * (diff * material.diffuse * diffuseSample.rgb);

	// the specular map decides, per pixel, how strong the highlight is
	vec3 reflectDir = reflect(-lightDir, norm);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
	vec3 specular = light.specular * (spec * material.specular * specularSample);

	FragColour = vec4(ambient + diffuse + specular, diffuseSample.a);
}