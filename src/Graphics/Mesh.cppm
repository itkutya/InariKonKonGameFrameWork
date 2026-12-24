export module Mesh;

import std;

import Vertex;
import VertexBuffer;

export namespace ikk
{
    //TODO: Put this into own class...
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

        [[nodiscard]] const VertexBuffer& getVertexBuffer() const noexcept;
        [[nodiscard]] VertexBuffer& getVertexBuffer() noexcept;

        [[nodiscard]] const IndexBuffer& getIndexBuffer() const noexcept;
        [[nodiscard]] IndexBuffer& getIndexBuffer() noexcept;

        [[nodiscard]] const VertexBuffer::Layout& getAttributes() const noexcept;
    private:
        IndexBuffer m_indexBuffer{};
        VertexBuffer m_vertexBuffer{};
    };
}

namespace ikk
{
    Mesh::Mesh(VertexBuffer vertices, IndexBuffer indices) noexcept
        : m_indexBuffer(std::move(indices)), m_vertexBuffer(std::move(vertices))
    {
    }

    const VertexBuffer& Mesh::getVertexBuffer() const noexcept
    {
        return this->m_vertexBuffer;
    }

    VertexBuffer& Mesh::getVertexBuffer() noexcept
    {
        return this->m_vertexBuffer;
    }

    const IndexBuffer& Mesh::getIndexBuffer() const noexcept
    {
        return this->m_indexBuffer;
    }

    IndexBuffer& Mesh::getIndexBuffer() noexcept
    {
        return this->m_indexBuffer;
    }

    const VertexBuffer::Layout& Mesh::getAttributes() const noexcept
    {
        return this->m_vertexBuffer.getAttributes();
    }
}