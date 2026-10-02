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

struct DirLight
{
	vec3 direction;
	vec3 ambient;
	vec3 diffuse;
	vec3 specular;
};

struct PointLight
{
	vec3 position;
	vec3 ambient;
	vec3 diffuse;
	vec3 specular;
	float constant;
	float linear;
	float quadratic;
};

struct SpotLight
{
	vec3 position;
	vec3 direction;
	vec3 ambient;
	vec3 diffuse;
	vec3 specular;
	float constant;
	float linear;
	float quadratic;
	float cutOff;		// cosine of the inner angle
	float outerCutOff;	// cosine of the outer angle
};

// which light is active; these numbers must match the constants in renderer.cpp
uniform int lightType;	// 0 = directional, 1 = point, 2 = spot

uniform Material material;
uniform DirLight dirLight;
uniform PointLight pointLight;
uniform SpotLight spotLight;
uniform vec3 viewPos;

// the phong maths shared by every light type.
//   lightDir:    unit vector from the fragment TOWARDS the light
//   attenuation: distance falloff, applied to all three components
//   intensity:   spotlight cone factor, applied to diffuse + specular only,
//                so the area outside the cone keeps a little ambient light
vec3 shade(vec3 lightDir, vec3 lightAmbient, vec3 lightDiffuse, vec3 lightSpecular,
           float attenuation, float intensity,
           vec3 norm, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
	float diff = max(dot(norm, lightDir), 0.0);
	vec3 reflectDir = reflect(-lightDir, norm);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

	vec3 ambient  = lightAmbient * material.ambient * diffuseTex;
	vec3 diffuse  = lightDiffuse * (diff * material.diffuse * diffuseTex);
	vec3 specular = lightSpecular * (spec * material.specular * specularTex);

	return attenuation * (ambient + intensity * (diffuse + specular));
}

float attenuate(float constant, float linear, float quadratic, float dist)
{
	return 1.0 / (constant + linear * dist + quadratic * dist * dist);
}

vec3 calcDirLight(DirLight light, vec3 norm, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
	// the stored direction is where the light travels; we need the way back towards it
	vec3 lightDir = normalize(-light.direction);
	return shade(lightDir, light.ambient, light.diffuse, light.specular,
	             1.0, 1.0, norm, viewDir, diffuseTex, specularTex);
}

vec3 calcPointLight(PointLight light, vec3 norm, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
	vec3 toLight = light.position - FragPos;
	float att = attenuate(light.constant, light.linear, light.quadratic, length(toLight));
	return shade(normalize(toLight), light.ambient, light.diffuse, light.specular,
	             att, 1.0, norm, viewDir, diffuseTex, specularTex);
}

vec3 calcSpotLight(SpotLight light, vec3 norm, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
	vec3 toLight = light.position - FragPos;
	vec3 lightDir = normalize(toLight);
	float att = attenuate(light.constant, light.linear, light.quadratic, length(toLight));

	// theta: cosine of the angle between "fragment -> light" and "light -> where it points" (negated)
	float theta = dot(lightDir, normalize(-light.direction));
	float epsilon = max(light.cutOff - light.outerCutOff, 0.0001);	// guards against dividing by zero
	float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

	return shade(lightDir, light.ambient, light.diffuse, light.specular,
	             att, intensity, norm, viewDir, diffuseTex, specularTex);
}

void main()
{
	vec4 diffuseSample = texture(material.diffuseMap, TexCoord);
	vec3 specularSample = texture(material.specularMap, TexCoord).rgb;

	vec3 norm = normalize(Normal);
	vec3 viewDir = normalize(viewPos - FragPos);

	vec3 result;
	if (lightType == 0)
		result = calcDirLight(dirLight, norm, viewDir, diffuseSample.rgb, specularSample);
	else if (lightType == 1)
		result = calcPointLight(pointLight, norm, viewDir, diffuseSample.rgb, specularSample);
	else
		result = calcSpotLight(spotLight, norm, viewDir, diffuseSample.rgb, specularSample);

	FragColour = vec4(result, diffuseSample.a);
}