module;

#include "assimp/Importer.hpp"
#include "assimp/postprocess.h"
#include "assimp/scene.h"

export module Model;

import std;

import Color;
import CommonVertexAttributes;
import Entity;
import EntityContext;
import Error;
import Log;
import Material;
import Mesh;
import ResourceTraits;
import Transform;
import Texture;
import Vertex;
import VertexBuffer;

export namespace ikk
{
    //TODO: FIX
    class [[nodiscard]] Model final
    {
    public:
        //TODO: Somehow add a function to choose what vertex attributes do you want to include
        [[nodiscard]] static std::expected<Model, Error> create(const EntityCreationKey& key, const std::filesystem::path& path) noexcept;

        [[nodiscard]] Model() noexcept = default;

        Model(const Model&) noexcept = default;
        Model(Model&&) noexcept = default;

        Model& operator=(const Model&) noexcept = default;
        Model& operator=(Model&&) noexcept = default;

        ~Model() noexcept = default;

        [[nodiscard]] const std::vector<Mesh>& getMeshes() const noexcept;
        [[nodiscard]] const std::vector<Material>& getMaterials() const noexcept;

        [[nodiscard]] const Transform3D& getTransform() const noexcept;
        [[nodiscard]] Transform3D& getTransform() noexcept;

        //TODO: a combine meshes function for static meshes. + merge vertex attributes if they are missing
    private:
        std::vector<Mesh> m_meshes{};
        std::vector<Material> m_materials{};

        EntityCreationKey m_key{};
        Entity m_entity{};

        [[nodiscard]] bool processNode(const aiScene& scene, const aiNode& node, const aiMatrix4x4& parentTransform) noexcept;
        [[nodiscard]] std::optional<Mesh> processMesh(const aiMesh& mesh, const aiMatrix4x4& parentTransform) noexcept;

        [[nodiscard]] static std::optional<VertexBuffer> processVertices(const aiMesh& mesh) noexcept;
        [[nodiscard]] static std::optional<IndexBuffer> processIndices(const aiMesh& mesh) noexcept;
        [[nodiscard]] bool processMaterials(const aiScene& scene, const std::filesystem::path& modelDirectory) noexcept;
    };
}

namespace ikk
{
    std::expected<Model, Error> Model::create(const EntityCreationKey& key, const std::filesystem::path& path) noexcept
    {
        Model model{};

        model.m_key = key;
        model.m_entity = Entity{key};

        Assimp::Importer importer{};

        constexpr std::uint32_t postProcessSteps =
            aiProcess_ValidateDataStructure     |
            aiProcess_JoinIdenticalVertices     |
            aiProcess_Triangulate               |
            aiProcess_SortByPType               |
            aiProcess_FixInfacingNormals        |
            aiProcess_ImproveCacheLocality      |
            aiProcess_RemoveRedundantMaterials  |
            aiProcess_GenSmoothNormals          |
            aiProcess_LimitBoneWeights          |
            aiProcess_OptimizeGraph             |
            aiProcess_OptimizeMeshes;
        const std::string pathString = path.string();

        const aiScene* scene = importer.ReadFile(pathString, postProcessSteps);

        if(scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0u || scene->mRootNode == nullptr)
        {
            Log::Error("Could not load model: {}", pathString);
            return std::unexpected{Error{"Could not load model."}};
        }

        {
            Transform3D modelTransform{};

            aiVector3D position{};
            aiQuaternion rotation{};
            aiVector3D scale{};

            scene->mRootNode->mTransformation.Decompose(scale, rotation, position);

            modelTransform.setLocalPosition({position.x, position.y, position.z});
            modelTransform.setLocalRotation({rotation.x, rotation.y, rotation.z, rotation.w});
            modelTransform.setLocalScale({scale.x, scale.y, scale.z});

            model.m_entity.addComponent<Transform3D>(std::move(modelTransform));
        }

        if (model.processNode(*scene, *scene->mRootNode, aiMatrix4x4{}) == false)
            return std::unexpected{Error{"Error while loading model."}};

        if (model.processMaterials(*scene, path.parent_path()) == false)
            return std::unexpected{Error{"Error while loading model materials."}};

        return std::expected<Model, Error>{std::move(model)};
    }

    const std::vector<Mesh>& Model::getMeshes() const noexcept
    {
        return this->m_meshes;
    }

    const std::vector<Material>& Model::getMaterials() const noexcept
    {
        return this->m_materials;
    }

    const Transform3D& Model::getTransform() const noexcept
    {
        return *this->m_entity.getComponent<Transform3D>();
    }

    Transform3D& Model::getTransform() noexcept
    {
        return *this->m_entity.getComponent<Transform3D>();
    }

    bool Model::processNode(const aiScene& scene, const aiNode& node, const aiMatrix4x4& parentTransform) noexcept
    {
        try
        {
            const aiMatrix4x4 transform = parentTransform * node.mTransformation;

            const auto meshes = std::span{scene.mMeshes, scene.mNumMeshes};
            for(const std::uint32_t meshIndex : std::span{node.mMeshes, node.mNumMeshes})
            {
                if (meshIndex < meshes.size())
                {
                    if (std::optional<Mesh> mesh = processMesh(*meshes[meshIndex], transform);
                        mesh.has_value() == true)
                    {
                        this->m_meshes.emplace_back(std::move(mesh.value()));
                    }
                    else
                        return false;
                }
            }

            return std::ranges::all_of(std::span{node.mChildren, node.mNumChildren},
                [this, &scene, &transform](const aiNode* child) noexcept
                {
                    return this->processNode(scene, *child, transform);
                });
        }
        catch (...)
        {
            return false;
        }
    }

    std::optional<Mesh> Model::processMesh(const aiMesh& mesh, const aiMatrix4x4& parentTransform) noexcept
    {
        try
        {
            std::optional<VertexBuffer> vertices = processVertices(mesh);
            std::optional<IndexBuffer> indices = processIndices(mesh);

            if (vertices.has_value() == false || indices.has_value() == false)
                return std::nullopt;

            Transform3D meshTransform{};

            aiVector3D position{};
            aiVector3D scale{};
            aiQuaternion rotation{};

            parentTransform.Decompose(scale, rotation, position);

            meshTransform.setLocalPosition({position.x, position.y, position.z});
            meshTransform.setLocalRotation({rotation.x, rotation.y, rotation.z, rotation.w});
            meshTransform.setLocalScale({scale.x, scale.y, scale.z});

            meshTransform.setParent(this->getTransform());

            return Mesh{ std::move(vertices.value()), std::move(indices.value()) };
        }
        catch (...)
        {
            return std::nullopt;
        }
    }

    //TODO: And this is a BIG ONE
    // Add bone transformation & animation
    /*
        model.nodeTransforms.clear();

        model.globalInverseTransform = scene->mRootNode->mTransformation;
        model.globalInverseTransform.Inverse();

        const auto loadNodeTransforms =
            [&model](this const auto& self, const aiNode& node, const aiMatrix4x4& parentTransform) noexcept -> void
            {
                const aiMatrix4x4 globalTransform = parentTransform * node.mTransformation;

                model.nodeTransforms.insert_or_assign(node.mName.C_Str(), globalTransform);

                for (const std::span children = std::span{node.mChildren, node.mNumChildren};
                     const aiNode* child : children)
                    self(*child, globalTransform);
            };
        loadNodeTransforms(*scene->mRootNode, aiMatrix4x4{});

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        std::vector<aiMatrix4x4> boneTransforms(mesh.mNumBones);

        std::size_t index = 0;
        for (const std::span bones = std::span{mesh.mBones, mesh.mNumBones};
             const aiBone* bone : bones)
        {
            const auto it = this->nodeTransforms.find(bone->mName.C_Str());
            if (it == this->nodeTransforms.end())
                return {};

            boneTransforms[index] = this->globalInverseTransform * it->second * bone->mOffsetMatrix;
            ++index;
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        std::vector<aiVector3D> skinnedPositions{};

        const bool hasBones = mesh.mNumBones > 0 && boneTransforms.size() == mesh.mNumBones;
        if (hasBones)
        {
            skinnedPositions.resize(mesh.mNumVertices, aiVector3D{0.f, 0.f, 0.f});

            std::vector<float> totalWeights(mesh.mNumVertices, 0.f);

            for (std::uint32_t boneIndex = 0; boneIndex < mesh.mNumBones; ++boneIndex)
            {
                const aiBone& bone = *mesh.mBones[boneIndex];
                const aiMatrix4x4& transform = boneTransforms[boneIndex];

                for (std::uint32_t weightIndex = 0; weightIndex < bone.mNumWeights; ++weightIndex)
                {
                    const aiVertexWeight& weight = bone.mWeights[weightIndex];

                    if (weight.mVertexId >= mesh.mNumVertices || weight.mWeight <= 0.f)
                        continue;

                    const aiVector3D transformedPosition = transform * positions[weight.mVertexId];

                    aiVector3D& position = skinnedPositions[weight.mVertexId];

                    position += transformedPosition * weight.mWeight;

                    totalWeights[weight.mVertexId] += weight.mWeight;
                }
            }

            for (std::uint32_t i = 0; i < mesh.mNumVertices; ++i)
            {
                const float totalWeight = totalWeights[i];

                if (totalWeight > 0.f)
                    skinnedPositions[i] /= totalWeight;
                else
                    skinnedPositions[i] = positions[i];
            }
        }

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

        const aiVector3D& pos = hasBones ? skinnedPositions[i] : positions[i];
    */

    std::optional<VertexBuffer> Model::processVertices(const aiMesh& mesh) noexcept
    {
        try
        {
            std::vector<Vertex> vertices{};
            vertices.reserve(mesh.mNumVertices);

            VertexBuffer::Layout layout{};
            const std::size_t attributeCount =
                static_cast<std::size_t>(mesh.HasPositions()) +
                static_cast<std::size_t>(mesh.HasNormals()) +
                static_cast<std::size_t>(mesh.HasVertexColors(0)) +
                static_cast<std::size_t>(mesh.HasTextureCoords(0)) +
                static_cast<std::size_t>(mesh.HasTangentsAndBitangents());

            layout.reserve(attributeCount);

            const std::span positions = std::span{mesh.mVertices, mesh.mNumVertices};
            const std::span normals = std::span{mesh.mNormals, mesh.mNumVertices};
            const std::span colors = std::span{mesh.mColors[0], mesh.mNumVertices};
            const std::span texCoords = std::span{mesh.mTextureCoords[0], mesh.mNumVertices};

            const auto buildLayout = [](std::uint32_t index) noexcept -> bool { return index == 0; };
            for (std::uint32_t i = 0; i < mesh.mNumVertices; ++i)
            {
                Vertex vertex{};

                if (mesh.HasPositions() == true)
                {
                    const aiVector3D& pos = positions[i];
                    const Position3D position3D{pos.x, pos.y, pos.z};

                    if (const std::expected<Vertex::Descriptor, Error> value = vertex.append(position3D);
                        value.has_value() == true)
                    {
                        if (buildLayout(i) == true)
                            layout.emplace_back(*value);
                    }
                    else
                        return std::nullopt;
                }

                if (mesh.HasNormals() == true)
                {
                    const aiVector3D normal = normals[i];
                    const Normal normal3D{normal.x, normal.y, normal.z};

                    if (const std::expected<Vertex::Descriptor, Error> value = vertex.append(normal3D);
                        value.has_value() == true)
                    {
                        if (buildLayout(i) == true)
                            layout.emplace_back(*value);
                    }
                    else
                        return std::nullopt;
                }

                if (mesh.HasVertexColors(0) == true)
                {
                    const aiColor4D color = colors[i];
                    const Color vertexColor
                    {
                        static_cast<std::uint8_t>(color.r * 255.f),
                        static_cast<std::uint8_t>(color.g * 255.f),
                        static_cast<std::uint8_t>(color.b * 255.f),
                        static_cast<std::uint8_t>(color.a * 255.f)
                    };

                    if (const std::expected<Vertex::Descriptor, Error> value = vertex.append(vertexColor);
                        value.has_value() == true)
                    {
                        if (buildLayout(i) == true)
                            layout.emplace_back(*value);
                    }
                    else
                        return std::nullopt;
                }

                if (mesh.HasTextureCoords(0) == true)
                {
                    const aiVector3D uv = texCoords[i];
                    const UV textureCoordinate{uv.x, uv.y};

                    if (const std::expected<Vertex::Descriptor, Error> value = vertex.append(textureCoordinate);
                        value.has_value() == true)
                    {
                        if (buildLayout(i) == true)
                            layout.emplace_back(*value);
                    }
                    else
                        return std::nullopt;
                }

                vertices.emplace_back(std::move(vertex));
            }

            return VertexBuffer{std::move(vertices), std::move(layout)};
        }
        catch (...)
        {
            return std::nullopt;
        }
    }

    std::optional<IndexBuffer> Model::processIndices(const aiMesh& mesh) noexcept
    {
        try
        {
            IndexBuffer indices{};

            if (mesh.HasFaces() == false)
                return std::nullopt;

            indices.reserve(static_cast<std::size_t>(mesh.mNumFaces) * 3);

            for (const aiFace& face : std::span{mesh.mFaces, mesh.mNumFaces})
            {
                if (face.mNumIndices != 3)
                    return std::nullopt;

                const std::span faceIndices = std::span{face.mIndices, face.mNumIndices};
                indices.append_range(faceIndices);
            }

            return indices;
        }
        catch (...)
        {
            return std::nullopt;
        }
    }

    bool Model::processMaterials(const aiScene& scene, const std::filesystem::path& modelDirectory) noexcept
    {
        try
        {
            this->m_materials.clear();
            this->m_materials.resize(scene.mNumMaterials);

            constexpr std::array<aiTextureType, 2> textureTypes
                {
                    aiTextureType_BASE_COLOR,
                    aiTextureType_DIFFUSE
                };

            for (const std::uint32_t materialIndex : std::views::iota(0u, scene.mNumMaterials))
            {
                const aiMaterial* assimpMaterial = scene.mMaterials[materialIndex];
                if (assimpMaterial == nullptr)
                    continue;

                aiString texturePath{};
                const auto textureType = std::ranges::find_if(textureTypes,
                    [assimpMaterial, &texturePath](const aiTextureType type) noexcept
                    {
                        return assimpMaterial->GetTexture(type, 0, &texturePath) == AI_SUCCESS;
                    });
                if (textureType == textureTypes.end())
                    continue;

                const std::filesystem::path sourcePath{texturePath.C_Str()};
                // Assimp names embedded textures with a * prefix; Texture::create handles disk paths only.
                if (sourcePath.empty() || texturePath.C_Str()[0] == '*')
                {
                    Log::Warning("Skipping embedded texture in model material {}.", materialIndex);
                    continue;
                }

                // const std::filesystem::path resolvedPath = sourcePath.is_absolute() ? sourcePath : modelDirectory / sourcePath;
                // if (std::expected<Texture, Error> texture = Texture::createFromFile(resolvedPath); texture.has_value() == true)
                //     this->m_materials[materialIndex].baseColorTexture = std::move(*texture);
                // else
                //     Log::Warning("Could not load model texture '{}'.", resolvedPath.string());
            }
            return true;
        }
        catch (...)
        {
            return false;
        }
    }
}
