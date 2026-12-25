module;

#include "assimp/Importer.hpp"
#include "assimp/material.h"
#include "assimp/postprocess.h"
#include "assimp/scene.h"

export module Model;

import std;

import Buffer;
import Color;
import CommonVertexAttributes;
import Error;
import IndexBuffer;
import Log;
import Mesh;
import Texture;
import Vertex;
import VertexBuffer;

export namespace ikk
{
    //TODO: And this is a BIG ONE
    // - Add bone transformation & animation
    class [[nodiscard]] Model final
    {
    public:
        //TODO: Somehow add a function to choose what vertex attributes do you want to include

        [[nodiscard]] static std::expected<Model, Error> createFromFile(
            const std::filesystem::path& pathToModel,
            const std::filesystem::path& materialsFolder) noexcept;

        [[nodiscard]] Model() noexcept = default;

        Model(const Model&) noexcept = default;
        Model(Model&&) noexcept = default;

        Model& operator=(const Model&) noexcept = default;
        Model& operator=(Model&&) noexcept = default;

        ~Model() noexcept = default;

        [[nodiscard]] const std::vector<Mesh>& getMeshes() const noexcept;
        [[nodiscard]] std::vector<std::reference_wrapper<const Texture>> getTextures(const Mesh& mesh) const noexcept;

        //TODO: a combine meshes function for static meshes. + merge vertex attributes if they are missing
    private:
        std::vector<Mesh> m_meshes{};
        std::vector<std::uint32_t> m_meshMaterialIndices{};
        std::unordered_map<std::filesystem::path, Texture> m_textures{};
        std::unordered_map<const Mesh*, std::vector<std::filesystem::path>> m_meshTexturePaths{};

        [[nodiscard]] bool processNode(const aiScene& scene, const aiNode& node) noexcept;
        [[nodiscard]] bool processMaterials(const aiScene& scene, const std::filesystem::path& textureFolder) noexcept;

        [[nodiscard]] static std::optional<std::filesystem::path> resolveMaterialTexturePath(
            const std::filesystem::path& textureFolder, const std::filesystem::path& materialTexturePath) noexcept;

        [[nodiscard]] static std::optional<Mesh> processMesh(const aiMesh& mesh) noexcept;
        [[nodiscard]] static std::optional<VertexBuffer> processVertices(const aiMesh& mesh) noexcept;
        [[nodiscard]] static std::optional<IndexBuffer> processIndices(const aiMesh& mesh) noexcept;
    };
}

namespace ikk
{
    std::expected<Model, Error> Model::createFromFile(
        const std::filesystem::path& pathToModel, const std::filesystem::path& materialsFolder) noexcept
    {
        try
        {
            const std::string modelPathString = pathToModel.string();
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

            const aiScene* scene = importer.ReadFile(modelPathString, postProcessSteps);
            if (scene == nullptr || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0u || scene->mRootNode == nullptr)
            {
                Log::Error("Could not load model: {}", modelPathString);
                return std::unexpected{Error{"Could not load model."}};
            }

            Model model{};
            model.m_meshes.reserve(scene->mNumMeshes);
            model.m_meshMaterialIndices.reserve(scene->mNumMeshes);

            if (model.processNode(*scene, *scene->mRootNode) == false)
                return std::unexpected{Error{"Error while loading model."}};

            if (model.processMaterials(*scene, materialsFolder) == false)
                return std::unexpected{Error{"Error while loading model materials."}};

            return std::expected<Model, Error>{std::move(model)};
        }
        catch (...)
        {
            return std::unexpected{Error{"Error while loading model."}};
        }
    }

    const std::vector<Mesh>& Model::getMeshes() const noexcept
    {
        return this->m_meshes;
    }

    std::vector<std::reference_wrapper<const Texture>> Model::getTextures(const Mesh& mesh) const noexcept
    {
        try
        {
            std::vector<std::reference_wrapper<const Texture>> textures{};
            const auto meshTexturePaths = this->m_meshTexturePaths.find(&mesh);
            if (meshTexturePaths == this->m_meshTexturePaths.end())
                return textures;

            textures.reserve(meshTexturePaths->second.size());
            for (const std::filesystem::path& texturePath : meshTexturePaths->second)
            {
                if (const auto texture = this->m_textures.find(texturePath); texture != this->m_textures.end())
                    textures.emplace_back(std::cref(texture->second));
            }
            return textures;
        }
        catch (...)
        {
            return std::vector<std::reference_wrapper<const Texture>>{};
        }
    }

    bool Model::processNode(const aiScene& scene, const aiNode& node) noexcept
    {
        try
        {
            const std::span sceneMeshes{scene.mMeshes, scene.mNumMeshes};
            const std::span nodeMeshIndices{node.mMeshes, node.mNumMeshes};

            for (const std::uint32_t meshIndex : nodeMeshIndices)
            {
                if (meshIndex >= sceneMeshes.size())
                    continue;

                const aiMesh& sourceMesh = *sceneMeshes[meshIndex];
                std::optional<Mesh> mesh = processMesh(sourceMesh);
                if (mesh.has_value() == false)
                    return false;

                this->m_meshes.emplace_back(std::move(*mesh));
                this->m_meshMaterialIndices.emplace_back(sourceMesh.mMaterialIndex);
            }

            const std::span children{node.mChildren, node.mNumChildren};
            return std::ranges::all_of(children,
                [this, &scene](const aiNode* child) noexcept
                {
                    return this->processNode(scene, *child);
                });
        }
        catch (...)
        {
            return false;
        }
    }

    bool Model::processMaterials(const aiScene& scene, const std::filesystem::path& textureFolder) noexcept
    {
        try
        {
            this->m_meshTexturePaths.reserve(this->m_meshes.size());

            if (this->m_meshMaterialIndices.size() != this->m_meshes.size())
                return false;

            const std::span materials = std::span{scene.mMaterials, scene.mNumMaterials};
            for (std::size_t meshIndex = 0; meshIndex < this->m_meshes.size(); ++meshIndex)
            {
                const std::uint32_t materialIndex = this->m_meshMaterialIndices[meshIndex];
                if (materialIndex >= scene.mNumMaterials || materials[materialIndex] == nullptr)
                    continue;

                const aiMaterial& assimpMaterial = *materials[materialIndex];
                const Mesh* mesh = &this->m_meshes[meshIndex];
                std::vector<std::filesystem::path>& meshTexturePaths = this->m_meshTexturePaths[mesh];

                for (std::int32_t typeValue = aiTextureType_DIFFUSE; typeValue <= static_cast<std::int32_t>(AI_TEXTURE_TYPE_MAX); ++typeValue)
                {
                    const auto textureType = static_cast<aiTextureType>(typeValue);
                    const std::uint32_t textureCount = assimpMaterial.GetTextureCount(textureType);

                    for (std::uint32_t textureIndex = 0; textureIndex < textureCount; ++textureIndex)
                    {
                        aiString texturePath{};
                        if (assimpMaterial.GetTexture(textureType, textureIndex, &texturePath) != AI_SUCCESS)
                            return false;

                        const std::filesystem::path relativePath{texturePath.C_Str()};
                        if (relativePath.empty())
                            continue;

                        const std::optional<std::filesystem::path> resolvedPath = resolveMaterialTexturePath(textureFolder, relativePath);
                        if (resolvedPath.has_value() == false)
                        {
                            Log::Error("Could not find material texture: {}", relativePath.string());
                            return false;
                        }

                        if (this->m_textures.contains(*resolvedPath) == false)
                        {
                            std::expected<Texture, Error> texture = Texture::createFromFile(*resolvedPath);
                            if (texture.has_value() == false)
                            {
                                Log::Error("Could not load material texture: {}", resolvedPath->string());
                                return false;
                            }

                            this->m_textures.emplace(*resolvedPath, std::move(*texture));
                        }

                        if (std::ranges::find(meshTexturePaths, *resolvedPath) == meshTexturePaths.end())
                            meshTexturePaths.emplace_back(*resolvedPath);
                    }
                }
            }
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    std::optional<std::filesystem::path> Model::resolveMaterialTexturePath(
        const std::filesystem::path& textureFolder, const std::filesystem::path& materialTexturePath) noexcept
    {
        try
        {
            if (materialTexturePath.empty())
                return std::nullopt;

            std::filesystem::path resolvedPath = textureFolder / materialTexturePath;
            std::error_code fileError{};
            if (std::filesystem::is_regular_file(resolvedPath, fileError) == false)
            {
                resolvedPath = textureFolder / materialTexturePath.filename();
                fileError.clear();
            }

            if (std::filesystem::is_regular_file(resolvedPath, fileError) == false)
                return std::nullopt;

            return std::optional{resolvedPath.lexically_normal()};
        }
        catch (...)
        {
            return std::nullopt;
        }
    }

    std::optional<Mesh> Model::processMesh(const aiMesh& mesh) noexcept
    {
        try
        {
            //TODO: Forcing indices might not be necessary, check later...
            std::optional<VertexBuffer> vertices = processVertices(mesh);
            std::optional<IndexBuffer> indices = processIndices(mesh);

            if (vertices.has_value() == false || indices.has_value() == false)
                return std::nullopt;

            return std::optional{Mesh{std::move(*vertices), std::move(*indices)}};
        }
        catch (...)
        {
            return std::nullopt;
        }
    }

    std::optional<VertexBuffer> Model::processVertices(const aiMesh& mesh) noexcept
    {
        try
        {
            const bool hasPositions = mesh.HasPositions();
            const bool hasNormals = mesh.HasNormals();
            const bool hasColors = mesh.HasVertexColors(0);
            const bool hasTextureCoordinates = mesh.HasTextureCoords(0);
            const bool hasTangents = mesh.HasTangentsAndBitangents();

            const std::span<const aiVector3D> positions = hasPositions == true
                ? std::span<const aiVector3D>{mesh.mVertices, mesh.mNumVertices}
                : std::span<const aiVector3D>{};
            const std::span<const aiVector3D> normals = hasNormals == true
                ? std::span<const aiVector3D>{mesh.mNormals, mesh.mNumVertices}
                : std::span<const aiVector3D>{};
            const std::span<const aiColor4D> colors = hasColors == true
                ? std::span<const aiColor4D>{mesh.mColors[0], mesh.mNumVertices}
                : std::span<const aiColor4D>{};
            const std::span<const aiVector3D> textureCoordinates = hasTextureCoordinates == true
                ? std::span<const aiVector3D>{mesh.mTextureCoords[0], mesh.mNumVertices}
                : std::span<const aiVector3D>{};
            const std::span<const aiVector3D> tangents = hasTangents == true
                ? std::span<const aiVector3D>{mesh.mTangents, mesh.mNumVertices}
                : std::span<const aiVector3D>{};
            const std::span<const aiVector3D> bitangents = hasTangents == true
                ? std::span<const aiVector3D>{mesh.mBitangents, mesh.mNumVertices}
                : std::span<const aiVector3D>{};

            std::size_t vertexStride = 0;
            std::size_t vertexAlignment = 1;
            const auto includeAttribute = [&]<class Attribute>() noexcept
                {
                    constexpr std::size_t alignment = alignof(Attribute);
                    vertexStride = Buffer::getAlignment(vertexStride, alignment);
                    vertexStride += Buffer::getAlignment(sizeof(Attribute), alignment);
                    vertexAlignment = std::max(vertexAlignment, alignment);
                };

            if (hasPositions == true)
                includeAttribute.operator()<Position3D>();
            if (hasNormals == true)
                includeAttribute.operator()<Normal>();
            if (hasColors == true)
                includeAttribute.operator()<Color>();
            if (hasTextureCoordinates == true)
                includeAttribute.operator()<UV>();
            if (hasTangents == true)
            {
                includeAttribute.operator()<Tangent>();
                includeAttribute.operator()<Bitanget>();
            }
            vertexStride = Buffer::getAlignment(vertexStride, vertexAlignment);

            std::vector<Vertex> vertices{};
            vertices.reserve(mesh.mNumVertices);

            VertexBuffer::Layout attributes{};
            attributes.reserve(static_cast<std::size_t>(hasPositions) +
                               static_cast<std::size_t>(hasNormals) +
                               static_cast<std::size_t>(hasColors) +
                               static_cast<std::size_t>(hasTextureCoordinates) +
                               (hasTangents == true ? 2 : 0));

            const auto appendAttribute = [&attributes](Vertex& vertex, const auto& value, bool buildLayout) noexcept
                {
                    try
                    {
                        const std::expected<Vertex::Descriptor, Error> descriptor = vertex.append(value);
                        if (descriptor.has_value() == false)
                            return false;

                        if (buildLayout == true)
                            attributes.emplace_back(*descriptor);
                        return true;
                    }
                    catch (...)
                    {
                        return false;
                    }
                };

            for (std::size_t index = 0; index < mesh.mNumVertices; ++index)
            {
                Vertex vertex{};
                vertex.reserve(vertexStride);

                if (hasPositions == true)
                {
                    const aiVector3D& position = positions[index];
                    if (appendAttribute(vertex, Position3D{position.x, position.y, position.z}, index == 0) == false)
                        return std::nullopt;
                }

                if (hasNormals == true)
                {
                    const aiVector3D& normal = normals[index];
                    if (appendAttribute(vertex, Normal{normal.x, normal.y, normal.z}, index == 0) == false)
                        return std::nullopt;
                }

                if (hasColors == true)
                {
                    const aiColor4D& color = colors[index];
                    const Color vertexColor
                        {
                            static_cast<std::uint8_t>(color.r * 255.f),
                            static_cast<std::uint8_t>(color.g * 255.f),
                            static_cast<std::uint8_t>(color.b * 255.f),
                            static_cast<std::uint8_t>(color.a * 255.f)
                        };
                    if (appendAttribute(vertex, vertexColor, index == 0) == false)
                        return std::nullopt;
                }

                if (hasTextureCoordinates == true)
                {
                    const aiVector3D& uv = textureCoordinates[index];
                    if (appendAttribute(vertex, UV{uv.x, uv.y}, index == 0) == false)
                        return std::nullopt;
                }

                if (hasTangents == true)
                {
                    const aiVector3D& tangent = tangents[index];
                    const aiVector3D& bitangent = bitangents[index];
                    if (appendAttribute(vertex, Tangent{tangent.x, tangent.y, tangent.z}, index == 0) == false ||
                        appendAttribute(vertex, Bitanget{bitangent.x, bitangent.y, bitangent.z}, index == 0) == false)
                        return std::nullopt;
                }

                vertices.emplace_back(std::move(vertex));
            }

            return std::optional{VertexBuffer{std::move(vertices), std::move(attributes)}};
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

            return std::optional{std::move(indices)};
        }
        catch (...)
        {
            return std::nullopt;
        }
    }
}
