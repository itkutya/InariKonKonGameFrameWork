module;

#include "assimp/Importer.hpp"
#include "assimp/postprocess.h"
#include "assimp/scene.h"

export module Model;

import std;

import CommonVertexAttributes;
import ResourceTraits;
import VertexBuffer;
import Material;
import Vertex;
import Mesh;

import Assert;
import Log;

export namespace ikk
{
    class [[nodiscard]] Model final
    {
    public:
        [[nodiscard]] Model() noexcept = default;
        [[nodiscard]] explicit Model(const std::filesystem::path& path) noexcept;

        Model(const Model&) noexcept = default;
        Model(Model&&) noexcept = default;

        Model& operator=(const Model&) noexcept = default;
        Model& operator=(Model&&) noexcept = default;

        ~Model() noexcept = default;
    private:
        std::vector<Mesh> m_meshes{};
        std::vector<Material> m_materials{};

        void processNode(const aiScene& scene, const aiNode& node, const aiMatrix4x4& transform) noexcept;
        [[nodiscard]] static Mesh processMesh(const aiMesh& mesh, const aiMatrix4x4& transform) noexcept;
        [[nodiscard]] static VertexBuffer processVertices(const aiMesh& mesh, const aiMatrix4x4& transform) noexcept;
        [[nodiscard]] static IndexBuffer processIndices(const aiMesh& mesh) noexcept;
        void processMaterial() noexcept;
    };

    template<>
    struct ResourceTraits<Model>
    {
        static constexpr bool defaultConstructible = true;

        using Constructors = std::variant
            <
                std::tuple<>
            >;
    };
}

namespace ikk
{
    Model::Model(const std::filesystem::path& path) noexcept
    {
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
            return;
        }

        this->processNode(*scene, *scene->mRootNode, scene->mRootNode->mTransformation);
    }

    void Model::processNode(const aiScene& scene, const aiNode& node, const aiMatrix4x4& transform) noexcept
    {
        const auto meshes = std::span{scene.mMeshes, scene.mNumMeshes};
        for(const std::uint32_t meshIndex : std::span{node.mMeshes, node.mNumMeshes})
            if (meshIndex < meshes.size())
                this->m_meshes.emplace_back(processMesh(*meshes[meshIndex], transform));

        for (const aiNode* child : std::span{node.mChildren, node.mNumChildren})
            if (child != nullptr)
                this->processNode(scene, *child, transform);
    }

    Mesh Model::processMesh(const aiMesh& mesh, const aiMatrix4x4& transform) noexcept
    {
        VertexBuffer vertices = processVertices(mesh, transform);
        IndexBuffer indices = processIndices(mesh);
        //processMaterial();
        return Mesh{ vertices, indices };
    }

    VertexBuffer Model::processVertices(const aiMesh& mesh, const aiMatrix4x4& transform) noexcept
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

        //TODO:
        for (const auto verticesPositions = std::span{mesh.mVertices, mesh.mNumVertices};
             const aiVector3D& position : verticesPositions)
        {
            Vertex vertex{};

        }

        return VertexBuffer{ vertices, layout };
    }

    IndexBuffer Model::processIndices(const aiMesh& mesh) noexcept
    {
        IndexBuffer indices{};

        if (mesh.HasFaces() == false)
            return indices;

        indices.reserve(static_cast<std::size_t>(mesh.mNumFaces) * 3);

        for (const aiFace& face : std::span{mesh.mFaces, mesh.mNumFaces})
        {
            assert(face.mNumIndices == 3);

            const auto faceIndices = std::span{face.mIndices, face.mNumIndices};
            indices.append_range(faceIndices);
        }

        return indices;
    }

    void Model::processMaterial() noexcept
    {
        //TODO:
    }
}