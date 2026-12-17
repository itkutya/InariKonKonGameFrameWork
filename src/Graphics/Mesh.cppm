export module Mesh;

import std;

import VertexBuffer;
import Vertex;

export namespace ikk
{
    using IndexBuffer = std::vector<std::uint32_t>;

    class [[nodiscard]] Mesh final
    {
    public:
        [[nodiscard]] Mesh() noexcept = default;
        [[nodiscard]] explicit Mesh(VertexBuffer vertices, IndexBuffer indices = {}) noexcept;

        Mesh(const Mesh&) noexcept = default;
        Mesh(Mesh&&) noexcept = default;

        Mesh& operator=(const Mesh&) noexcept = default;
        Mesh& operator=(Mesh&&) noexcept = default;

        ~Mesh() noexcept = default;

        [[nodiscard]] std::span<const Vertex> vertices() const noexcept;
        [[nodiscard]] std::span<const std::uint32_t> indices() const noexcept;

        [[nodiscard]] const VertexBuffer::Layout& getAttributes() const noexcept;
    private:
        IndexBuffer m_indexBuffer{};
        VertexBuffer m_vertexBuffer{};
    };
}

namespace ikk
{
    Mesh::Mesh(VertexBuffer  vertices, IndexBuffer  indices) noexcept
        : m_indexBuffer(std::move(indices)), m_vertexBuffer(std::move(vertices))
    {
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
}