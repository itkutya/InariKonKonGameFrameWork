export module Mesh;

import std;

import Entity;
import EntityContext;
import Transform;
import Vertex;
import VertexBuffer;

export namespace ikk
{
    using IndexBuffer = std::vector<std::uint32_t>;

    class [[nodiscard]] Mesh final
    {
    public:
        [[nodiscard]] Mesh() noexcept = default;
        [[nodiscard]] explicit Mesh(const EntityCreationKey& key, VertexBuffer vertices, IndexBuffer indices = {}, Transform3D transform = {}) noexcept;

        Mesh(const Mesh&) noexcept = default;
        Mesh(Mesh&&) noexcept = default;

        Mesh& operator=(const Mesh&) noexcept = default;
        Mesh& operator=(Mesh&&) noexcept = default;

        ~Mesh() noexcept = default;

        [[nodiscard]] std::span<const Vertex> vertices() const noexcept;
        [[nodiscard]] std::span<const std::uint32_t> indices() const noexcept;

        [[nodiscard]] const VertexBuffer::Layout& getAttributes() const noexcept;

        [[nodiscard]] const Transform3D& getTransform() const noexcept;
    private:
        IndexBuffer m_indexBuffer{};
        VertexBuffer m_vertexBuffer{};
        Entity m_entity{};
        //TODO: Add mesh renderer here somehow (?)
    };
}

namespace ikk
{
    Mesh::Mesh(const EntityCreationKey& key, VertexBuffer vertices, IndexBuffer indices, Transform3D transform) noexcept
        : m_indexBuffer(std::move(indices)), m_vertexBuffer(std::move(vertices)), m_entity(key)
    {
        this->m_entity.addComponent<Transform3D>(transform);
    }

    std::span<const Vertex> Mesh::vertices() const noexcept
    {
        return this->m_vertexBuffer.vertices();
    }

    std::span<const std::uint32_t> Mesh::indices() const noexcept
    {
        return this->m_indexBuffer;
    }

    const VertexBuffer::Layout& Mesh::getAttributes() const noexcept
    {
        return this->m_vertexBuffer.getAttributes();
    }

    const Transform3D& Mesh::getTransform() const noexcept
    {
        return *this->m_entity.getComponent<Transform3D>();
    }
}