#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

// per copy data, only read when instanced is true (a mat4 takes up locations 3 to 6)
layout (location = 3) in mat4 aInstanceModel;
layout (location = 7) in vec3 aInstanceAmbient;
layout (location = 8) in vec3 aInstanceDiffuse;
layout (location = 9) in float aInstanceOpacity;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
out vec3 InstanceAmbient;
out vec3 InstanceDiffuse;
out float InstanceOpacity;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;
uniform mat3 normalMatrix;
uniform bool instanced;

// outline.vs must produce identical depths, or a depth tested outline mask comes out speckled
invariant gl_Position;

// the matrix that carries normals along with a model matrix
mat3 normalMatrixOf(mat3 m)
{
	mat3 cofactor = mat3(cross(m[1], m[2]), cross(m[2], m[0]), cross(m[0], m[1]));
	return cofactor * (dot(m[0], cofactor[0]) < 0.0 ? -1.0 : 1.0);
}

void main()
{
	// normal draws use the uniforms, batched draws use the data stored for each copy
	mat4 modelMatrix = model;
	mat3 normalMat = normalMatrix;

	if (instanced)
	{
		modelMatrix = aInstanceModel;
		normalMat = normalMatrixOf(mat3(aInstanceModel));
	}

	vec4 worldPos = modelMatrix * vec4(aPos, 1.0);
	FragPos = vec3(worldPos);
	Normal = normalMat * aNormal;
	TexCoord = aTexCoord;
	InstanceAmbient = aInstanceAmbient;
	InstanceDiffuse = aInstanceDiffuse;
	InstanceOpacity = aInstanceOpacity;

	gl_Position = proj * view * worldPos;
}