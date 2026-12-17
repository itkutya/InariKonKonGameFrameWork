export module VertexBuffer;

import std;

import Assert;
import Vertex;

export namespace ikk
{
    template<class... Attributes>
    struct VertexFormat final
    {
        using Types = std::tuple<std::remove_cvref_t<Attributes>...>;
    };

    template<class... Attributes>
    [[nodiscard]] inline constexpr VertexFormat<Attributes...>::Types vertex(Attributes&&... attributes) noexcept
    {
        return typename VertexFormat<Attributes...>::Types{ std::forward<Attributes>(attributes)... };
    }

    class [[nodiscard]] VertexBuffer final
    {
    public:
        using Layout = std::vector<Vertex::Descriptor>;

        [[nodiscard]] constexpr VertexBuffer() noexcept = default;
        explicit VertexBuffer(std::vector<Vertex> vertices, Layout attributes) noexcept;

        template<class... Attributes, class... Vertices>
            requires (sizeof...(Attributes) > 0) && (std::same_as<std::remove_cvref_t<Vertices>, typename VertexFormat<Attributes...>::Types> && ...)
        [[nodiscard]] explicit constexpr VertexBuffer(std::tuple<Attributes...> first, Vertices&&... rest) noexcept;

        constexpr VertexBuffer(const VertexBuffer&) noexcept = default;
        constexpr VertexBuffer(VertexBuffer&&) noexcept = default;

        constexpr VertexBuffer& operator=(const VertexBuffer&) noexcept = default;
        constexpr VertexBuffer& operator=(VertexBuffer&&) noexcept = default;

        constexpr ~VertexBuffer() noexcept = default;

        [[nodiscard]] constexpr const Vertex& operator[](std::size_t index) const noexcept;
        [[nodiscard]] constexpr Vertex& operator[](std::size_t index) noexcept;

        void append(const Vertex& vertex) noexcept;
        void append_range(std::span<const Vertex> range) noexcept;

        [[nodiscard]] constexpr std::size_t size() const noexcept;
        [[nodiscard]] constexpr std::size_t stride() const noexcept;
        [[nodiscard]] constexpr std::size_t vertexCount() const noexcept;

        [[nodiscard]] constexpr const Layout& getAttributes() const noexcept;

        [[nodiscard]] constexpr std::span<const Vertex> vertices() const noexcept;
        [[nodiscard]] constexpr std::span<Vertex> vertices() noexcept;

        [[nodiscard]] constexpr std::vector<Vertex>::const_iterator begin() const noexcept;
        [[nodiscard]] constexpr std::vector<Vertex>::iterator begin() noexcept;

        [[nodiscard]] constexpr std::vector<Vertex>::const_iterator end() const noexcept;
        [[nodiscard]] constexpr std::vector<Vertex>::iterator end() noexcept;
    private:
        std::vector<Vertex> m_vertices{};
        Layout m_attributes{};
        std::size_t m_stride{};
    };
}

namespace ikk
{
    VertexBuffer::VertexBuffer(std::vector<Vertex> vertices, Layout attributes) noexcept
        : m_vertices(std::move(vertices)), m_attributes(std::move(attributes))
    {
        this->m_stride = this->m_vertices.empty() ? 0 : this->m_vertices.front().size();
        assert(std::ranges::all_of(this->m_vertices,
            [this](const Vertex& vertex) noexcept
            {
                return vertex.size() == this->m_stride;
            }));
    }

    template<class... Attributes, class... Vertices>
        requires (sizeof...(Attributes) > 0) && (std::same_as<std::remove_cvref_t<Vertices>, typename VertexFormat<Attributes...>::Types> && ...)
    constexpr VertexBuffer::VertexBuffer(std::tuple<Attributes...> first, Vertices&&... rest) noexcept
        : m_stride(Vertex::calculateStride<Attributes...>())
    {
        this->m_vertices.reserve(1 + sizeof...(Vertices));

        const auto append = [this](const auto& data)
        {
            std::apply([this](const Attributes&... attributes)
            {
                this->m_vertices.emplace_back(attributes...);
            }, data);
        };

        append(first);
        (append(std::forward<Vertices>(rest)), ...);

        this->m_attributes.assign_range(Vertex::createLayout<Attributes...>());

        assert(std::ranges::all_of(this->m_vertices,
            [this](const Vertex& vertex) noexcept
            {
                return vertex.size() == this->m_stride;
            }));
    }

    constexpr const Vertex& VertexBuffer::operator[](std::size_t index) const noexcept
    {
        assert(index < this->m_vertices.size());
        return this->m_vertices[index];
    }

    constexpr Vertex& VertexBuffer::operator[](std::size_t index) noexcept
    {
        assert(index < this->m_vertices.size());
        return this->m_vertices[index];
    }

    void VertexBuffer::append(const Vertex& vertex) noexcept
    {
        if (this->m_vertices.empty())
            this->m_stride = vertex.size();
        //TODO: update attributes as well...

        assert(vertex.size() == this->m_stride);

        this->m_vertices.emplace_back(vertex);
    }

    void VertexBuffer::append_range(std::span<const Vertex> range) noexcept
    {
        if (range.empty())
            return;

        if (this->m_vertices.empty())
            this->m_stride = range.front().size();
        //TODO: update attributes as well...

        assert(std::ranges::all_of(range,
            [this](const Vertex& vertex) noexcept
            {
                return vertex.size() == this->m_stride;
            }));

        this->m_vertices.append_range(range);
    }

    constexpr std::size_t VertexBuffer::size() const noexcept
    {
        return this->stride() * this->vertexCount();
    }

    constexpr std::size_t VertexBuffer::stride() const noexcept
    {
        return this->m_stride;
    }

    constexpr std::size_t VertexBuffer::vertexCount() const noexcept
    {
        return this->m_vertices.size();
    }

    constexpr const VertexBuffer::Layout& VertexBuffer::getAttributes() const noexcept
    {
        return this->m_attributes;
    }

    constexpr std::span<const Vertex> VertexBuffer::vertices() const noexcept
    {
        return this->m_vertices;
    }

    constexpr std::span<Vertex> VertexBuffer::vertices() noexcept
    {
        return this->m_vertices;
    }

    constexpr std::vector<Vertex>::const_iterator VertexBuffer::begin() const noexcept
    {
        return this->m_vertices.begin();
    }

    constexpr std::vector<Vertex>::iterator VertexBuffer::begin() noexcept
    {
        return this->m_vertices.begin();
    }

    constexpr std::vector<Vertex>::const_iterator VertexBuffer::end() const noexcept
    {
        return this->m_vertices.end();
    }

    constexpr std::vector<Vertex>::iterator VertexBuffer::end() noexcept
    {
        return this->m_vertices.end();
    }
}
