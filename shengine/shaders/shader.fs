#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
in vec3 InstanceAmbient;
in vec3 InstanceDiffuse;
in float InstanceOpacity;

out vec4 FragColour;

#if !defined(MAX_DIR_LIGHTS) || !defined(MAX_POINT_LIGHTS) || !defined(MAX_SPOT_LIGHTS)
#error "the light limits are missing, they are added by the engine when the shader is compiled"
#endif

struct Material
{
	vec3 ambient;
	vec3 diffuse;
	vec3 specular;
	float shininess;
	float opacity;
	float alphaCutoff; // 0 keeps every fragment
	bool twoSided; // light the back of a face as if it were the front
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
	float cutOff;
	float outerCutOff;
};

uniform Material material;
uniform vec3 viewPos;
uniform bool instanced;

vec3 matAmbient;
vec3 matDiffuse;

uniform int numDirLights;
uniform int numPointLights;
uniform int numSpotLights;

uniform DirLight dirLights[MAX_DIR_LIGHTS];
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform SpotLight spotLights[MAX_SPOT_LIGHTS];

uniform bool uShowDepth;
uniform float uNear;
uniform float uFar;

float lineariseDepth(float depth)
{
	float ndc = depth * 2.f - 1.f;
	return (2.f * uNear * uFar) / (uFar + uNear - ndc * (uFar - uNear));
}

vec3 shade(vec3 lightDir, vec3 lightAmbient, vec3 lightDiffuse, vec3 lightSpecular,
           float attenuation, float intensity,
           vec3 norm, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
	float diff = max(dot(norm, lightDir), 0.0);
	vec3 reflectDir = reflect(-lightDir, norm);
	float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

	vec3 ambient  = lightAmbient * matAmbient * diffuseTex;
	vec3 diffuse  = lightDiffuse * (diff * matDiffuse * diffuseTex);
	vec3 specular = lightSpecular * (spec * material.specular * specularTex);

	return attenuation * (ambient + intensity * (diffuse + specular));
}

float attenuate(float constant, float linear, float quadratic, float dist)
{
	return 1.0 / (constant + linear * dist + quadratic * dist * dist);
}

vec3 calcDirLight(DirLight light, vec3 norm, vec3 viewDir, vec3 diffuseTex, vec3 specularTex)
{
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

	float theta = dot(lightDir, normalize(-light.direction));
	float epsilon = max(light.cutOff - light.outerCutOff, 0.0001);
	float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

	return shade(lightDir, light.ambient, light.diffuse, light.specular,
	             att, intensity, norm, viewDir, diffuseTex, specularTex);
}

void main()
{
	vec4 diffuseSample = texture(material.diffuseMap, TexCoord);
	float alpha = diffuseSample.a * material.opacity * (instanced ? InstanceOpacity : 1.0);

	// a discarded fragment writes no colour, depth or stencil
	if (alpha < material.alphaCutoff) discard;

	if (uShowDepth)
	{
		float d = lineariseDepth(gl_FragCoord.z) / uFar;
		FragColour = vec4(vec3(d), 1.f);
		return;
	}
	matAmbient = instanced ? InstanceAmbient : material.ambient;
	matDiffuse = instanced ? InstanceDiffuse : material.diffuse;

	vec3 specularSample = texture(material.specularMap, TexCoord).rgb;

	vec3 norm = normalize(Normal);
	if (material.twoSided && !gl_FrontFacing) norm = -norm;
	vec3 viewDir = normalize(viewPos - FragPos);

	vec3 result = vec3(0.0);

	for (int i = 0; i < min(numDirLights, MAX_DIR_LIGHTS); i++)
		result += calcDirLight(dirLights[i], norm, viewDir, diffuseSample.rgb, specularSample);

	for (int i = 0; i < min(numPointLights, MAX_POINT_LIGHTS); i++)
		result += calcPointLight(pointLights[i], norm, viewDir, diffuseSample.rgb, specularSample);

	for (int i = 0; i < min(numSpotLights, MAX_SPOT_LIGHTS); i++)
		result += calcSpotLight(spotLights[i], norm, viewDir, diffuseSample.rgb, specularSample);

	FragColour = vec4(result, alpha);
}