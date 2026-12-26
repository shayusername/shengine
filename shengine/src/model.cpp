#include "shengine/model.h"

#include <cstring>
#include <assimp/GltfMaterial.h>

namespace
{
	namespace fs = std::filesystem;

	// assimp stores matrices row by row and glm column by column
	glm::mat4 toGlm(const aiMatrix4x4& m)
	{
		return glm::transpose(glm::make_mat4(&m.a1));
	}

	// everything needed while translating one assimp scene, it lives only for the duration of a load
	struct Loader
	{
		fs::path directory;	// folder of the model file
		std::vector<sh::Mesh>& meshes; // output
		std::unordered_map<std::string, std::shared_ptr<sh::Texture>> textureCache;	// path -> texture

		// ---- nodes: walk the tree, collecting every mesh ----
		void processNode(const aiNode* node, const aiScene* scene, const glm::mat4& parent)
		{
			// a node's transform is relative to its parent, so accumulate down the tree
			const glm::mat4 transform = parent * toGlm(node->mTransformation);

			for (unsigned int i = 0; i < node->mNumMeshes; i++)
				meshes.push_back(processMesh(scene->mMeshes[node->mMeshes[i]], scene, transform));

			for (unsigned int i = 0; i < node->mNumChildren; i++)
				processNode(node->mChildren[i], scene, transform);
		}

		// ---- meshes: aiMesh -> sh::Mesh ----
		sh::Mesh processMesh(const aiMesh* mesh, const aiScene* scene, const glm::mat4& transform)
		{
			// normals are directions, so they use the normal matrix rather than the transform itself
			const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(transform)));

			std::vector<sh::Vertex> vertices;
			vertices.reserve(mesh->mNumVertices);

			for (unsigned int i = 0; i < mesh->mNumVertices; i++)
			{
				sh::Vertex vertex;

				const aiVector3D& p = mesh->mVertices[i];
				vertex.position = glm::vec3(transform * glm::vec4(p.x, p.y, p.z, 1.f));

				if (mesh->HasNormals())
				{
					const aiVector3D& n = mesh->mNormals[i];
					vertex.normal = glm::normalize(normalMatrix * glm::vec3(n.x, n.y, n.z));
				}
				else
					vertex.normal = glm::vec3(0.f, 1.f, 0.f);

				// a mesh can have up to 8 UV sets; we only use the first
				if (mesh->HasTextureCoords(0))
				{
					const aiVector3D& t = mesh->mTextureCoords[0][i];
					vertex.uv = glm::vec2(t.x, t.y);
				}
				else
					vertex.uv = glm::vec2(0.f);

				vertices.push_back(vertex);
			}

			std::vector<unsigned int> indices;
			indices.reserve(mesh->mNumFaces * 3);

			// a node with a negative scale mirrors its mesh which turns the triangles inside out
			const bool mirrored = glm::determinant(glm::mat3(transform)) < 0.f;

			for (unsigned int i = 0; i < mesh->mNumFaces; i++)
			{
				const aiFace& face = mesh->mFaces[i];
				if (face.mNumIndices != 3) continue; // stray lines or points, mesh only draws triangles
				indices.push_back(face.mIndices[0]);
				indices.push_back(face.mIndices[mirrored ? 2 : 1]);
				indices.push_back(face.mIndices[mirrored ? 1 : 2]);
			}

			sh::Material material;
			if (mesh->mMaterialIndex < scene->mNumMaterials) material = processMaterial(scene->mMaterials[mesh->mMaterialIndex]);

			return sh::Mesh(std::move(vertices), std::move(indices), std::move(material));
		}

		// ---- materials: aiMaterial -> sh::Material ----
		sh::Material processMaterial(const aiMaterial* material)
		{
			sh::Material result;

			result.diffuseMap = loadTexture(material, aiTextureType_DIFFUSE);
			if (!result.diffuseMap) result.diffuseMap = loadTexture(material, aiTextureType_BASE_COLOR); // glTF-style name
			result.specularMap = loadTexture(material, aiTextureType_SPECULAR);

			aiColor3D colour;

			// with a diffuse texture the texture supplies the colour, so the tints are white
			if (result.diffuseMap) result.ambient = result.diffuse = glm::vec3(1.f);
			else if (material->Get(AI_MATKEY_COLOR_DIFFUSE, colour) == aiReturn_SUCCESS) result.ambient = result.diffuse = glm::vec3(colour.r, colour.g, colour.b);
			if (result.specularMap) result.specular = glm::vec3(1.f);
			else if (material->Get(AI_MATKEY_COLOR_SPECULAR, colour) == aiReturn_SUCCESS) result.specular = glm::vec3(colour.r, colour.g, colour.b);

			float shininess = 0.f;
			if (material->Get(AI_MATKEY_SHININESS, shininess) == aiReturn_SUCCESS && shininess > 0.f) result.shininess = glm::clamp(shininess, 1.f, 256.f);	// .mtl files can ask for 1000

			// .mtl "d" and FBX transparency. A value of 0 is usually an export mistake, so it is ignored
			float opacity = 1.f;
			if (material->Get(AI_MATKEY_OPACITY, opacity) == aiReturn_SUCCESS && opacity > 0.f && opacity < 1.f)
			{
				result.opacity = opacity;
				result.blend = sh::BlendMode::Alpha;
			}

			// set by glTF's doubled sided and some other formats
			int twoSided = 0;
			if (material->Get(AI_MATKEY_TWOSIDED, twoSided) == aiReturn_SUCCESS && twoSided) result.cull = sh::CullMode::None;

			// glTF says exactly what it wants
			aiString mode;
			if (material->Get(AI_MATKEY_GLTF_ALPHAMODE, mode) == aiReturn_SUCCESS)
			{
				if (std::strcmp(mode.C_Str(), "MASK") == 0)
				{
					result.blend = sh::BlendMode::Cutout;
					material->Get(AI_MATKEY_GLTF_ALPHACUTOFF, result.alphaCutoff);
				}
				else if (std::strcmp(mode.C_Str(), "BLEND") == 0) result.blend = sh::BlendMode::Alpha;
				else result.blend = sh::BlendMode::Opaque;
			}

			return result;
		}

		// ---- textures: load once per file, share afterwards ----
		std::shared_ptr<sh::Texture> loadTexture(const aiMaterial* material, aiTextureType type)
		{
			if (material->GetTextureCount(type) == 0) return nullptr;

			aiString name;
			material->GetTexture(type, 0, &name); // only the first texture of each type is used
			std::string file = name.C_Str();

			if (!file.empty() && file[0] == '*')
			{
				std::cerr << "warning: embedded textures aren't supported yet; mesh will be untextured\n";
				return nullptr;
			}

			std::replace(file.begin(), file.end(), '\\', '/'); // .mtl files from Windows tools use backslashes
			const std::string fullPath = (directory / file).generic_string();

			auto cached = textureCache.find(fullPath);
			if (cached != textureCache.end()) return cached->second;

			try
			{
				auto texture = std::make_shared<sh::Texture>(fullPath);
				textureCache.emplace(fullPath, texture);
				return texture;
			}
			catch (const std::exception& e)
			{
				// a missing texture shouldn't stop the whole model loading
				std::cerr << "warning: " << e.what() << " (drawing untextured)\n";
				textureCache.emplace(fullPath, nullptr); // remember the failure so we warn once, not per mesh
				return nullptr;
			}
		}
	};
}

namespace sh
{
	Model::Model(const std::string& path, const ModelOptions& options) : m_path(path)
	{
		unsigned int flags = aiProcess_Triangulate // quads and polygons -> triangles
			| aiProcess_GenSmoothNormals // only generates normals the file lacks
			| aiProcess_JoinIdenticalVertices; // share vertices between faces, smaller index buffers
		if (options.flipUVs) flags |= aiProcess_FlipUVs;

		Assimp::Importer importer;
		const aiScene* scene = importer.ReadFile(path, flags);

		if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) throw std::runtime_error("failed to load model '" + path + "': " + importer.GetErrorString());

		Loader loader{ fs::path(path).parent_path(), m_meshes, {} };
		loader.processNode(scene->mRootNode, scene, glm::mat4(1.f));

		if (m_meshes.empty()) throw std::runtime_error("model '" + path + "' contains no triangle meshes");
	}
}