module;

#include "glad/gl.h"

export module ObjectBuffers;

import std;

import Color;
import CommonVertexAttributes;
import Matrix;
import Vector;
import Vertex;
import VertexBuffer;
import IndexBuffer;
import TypeUtils;

import Assert;

export namespace ikk
{
    class ObjectBuffers
    {
    public:
        ObjectBuffers(const VertexBuffer& vertices, const IndexBuffer& indices) noexcept;

        ObjectBuffers(const ObjectBuffers&) noexcept = delete;
        ObjectBuffers(ObjectBuffers&& other) noexcept;

        ObjectBuffers& operator=(const ObjectBuffers&) noexcept = delete;
        ObjectBuffers& operator=(ObjectBuffers&& other) noexcept;

        ~ObjectBuffers() noexcept;

        void bind() noexcept;
    private:
        GLuint m_vertexArray = 0;
        GLuint m_vertexBuffer = 0;
        GLuint m_indexBuffer = 0;
    };
}

namespace ikk
{
    enum struct AttributeType : GLenum
    {
        Unknown         = 0,
        Bool            = GL_BOOL,
        Byte            = GL_BYTE,
        UnsignedByte    = GL_UNSIGNED_BYTE,
        Short           = GL_SHORT,
        UnsignedShort   = GL_UNSIGNED_SHORT,
        Int             = GL_INT,
        UnsignedInt     = GL_UNSIGNED_INT,
        Float           = GL_FLOAT,
        Double          = GL_DOUBLE,
    };

    struct AttributeFormat final
    {
        AttributeType attributeType = AttributeType::Unknown;
        GLint componentCount{};
    };

    std::optional<AttributeFormat> resolveTypeHash(std::size_t hash) noexcept
    {
        //TODO:
        constexpr AttributeFormat float1{ .attributeType = AttributeType::Float, .componentCount = 1 };
        constexpr AttributeFormat int1{ .attributeType = AttributeType::Int, .componentCount = 1 };
        constexpr AttributeFormat uint1{ .attributeType = AttributeType::UnsignedInt, .componentCount = 1 };
        constexpr AttributeFormat float2{ .attributeType = AttributeType::Float, .componentCount = 2 };
        constexpr AttributeFormat float3{ .attributeType = AttributeType::Float, .componentCount = 3 };
        constexpr AttributeFormat float4{ .attributeType = AttributeType::Float, .componentCount = 4 };
        constexpr AttributeFormat float9{ .attributeType = AttributeType::Float, .componentCount = 9 };
        constexpr AttributeFormat float16{ .attributeType = AttributeType::Float, .componentCount = 16 };
        constexpr AttributeFormat color4{ .attributeType = AttributeType::UnsignedByte, .componentCount = 4 };

        static const std::array typeToAttributeMap =
            {
                std::pair{getTypeHashOf<float>(), float1},
                std::pair{getTypeHashOf<std::int32_t>(), int1},
                std::pair{getTypeHashOf<std::uint32_t>(), uint1},
                std::pair{getTypeHashOf<Vec2f>(), float2},
                std::pair{getTypeHashOf<Vec3f>(), float3},
                std::pair{getTypeHashOf<Vec4f>(), float4},
                std::pair{getTypeHashOf<Mat3x3f>(), float9},
                std::pair{getTypeHashOf<Mat4x4f>(), float16},
                std::pair{getTypeHashOf<Color>(), color4},
                std::pair{getTypeHashOf<Colorf>(), float4},
            };

        for (const auto& [typeHash, format] : typeToAttributeMap)
            if (hash == typeHash)
                return format;
        return std::nullopt;
    }

    ObjectBuffers::ObjectBuffers(const VertexBuffer& vertices, const IndexBuffer& indices) noexcept
    {
        if (vertices.size() == 0)
            return;

        glGenVertexArrays(1, &this->m_vertexArray);
        glGenBuffers(1, &this->m_vertexBuffer);

        glBindVertexArray(this->m_vertexArray);
        glBindBuffer(GL_ARRAY_BUFFER, this->m_vertexBuffer);

        std::vector<std::byte> vertexData{};
        vertexData.reserve(vertices.size());
        for (const Vertex& vertex : vertices)
            vertexData.append_range(vertex.data());

        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertexData.size()), vertexData.data(), GL_STATIC_DRAW);

        const VertexBuffer::Layout& attributes = vertices.getAttributes();

        GLuint index{};
        for (const Vertex::Descriptor& attribute : attributes)
        {
            const std::optional<AttributeFormat> format = resolveTypeHash(attribute.hash);

            if (format.has_value() == false)
                continue;

            const std::size_t stride = vertices.stride();
            const void* offset = reinterpret_cast<const void*>(attribute.offset);

            //TODO:
            if (const bool isInteger = format->attributeType == AttributeType::Int || format->attributeType == AttributeType::UnsignedInt;
                isInteger == true)
            {
                glVertexAttribIPointer(index, format->componentCount, std::to_underlying(format->attributeType),
                                       static_cast<GLsizei>(stride), offset);
            }
            else
            {
                glVertexAttribPointer(index, format->componentCount, std::to_underlying(format->attributeType),
                                      format->attributeType == AttributeType::UnsignedByte ? GL_TRUE : GL_FALSE,
                                      static_cast<GLsizei>(stride), offset);
            }


            glEnableVertexAttribArray(index);
            ++index;
        }

        if (indices.empty() == false)
        {
            glGenBuffers(1, &this->m_indexBuffer);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->m_indexBuffer);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                         static_cast<GLsizeiptr>(indices.size() * sizeof(std::uint32_t)),
                         indices.data(), GL_STATIC_DRAW);
        }
    }

    ObjectBuffers::ObjectBuffers(ObjectBuffers&& other) noexcept
        : m_vertexArray(std::exchange(other.m_vertexArray, 0)),
          m_vertexBuffer(std::exchange(other.m_vertexBuffer, 0)),
          m_indexBuffer(std::exchange(other.m_indexBuffer, 0))
    {
    }

    ObjectBuffers& ikk::ObjectBuffers::operator=(ObjectBuffers&& other) noexcept
    {
        if (this != &other)
        {
            if (m_indexBuffer != 0) glDeleteBuffers(1, &m_indexBuffer);
            if (m_vertexBuffer != 0) glDeleteBuffers(1, &m_vertexBuffer);
            if (m_vertexArray != 0) glDeleteVertexArrays(1, &m_vertexArray);

            this->m_vertexArray = std::exchange(other.m_vertexArray, 0);
            this->m_vertexBuffer = std::exchange(other.m_vertexBuffer, 0);
            this->m_indexBuffer = std::exchange(other.m_indexBuffer, 0);
        }
        return *this;
    }

    ObjectBuffers::~ObjectBuffers() noexcept
    {
        if (this->m_indexBuffer != 0)  glDeleteBuffers(1, &this->m_indexBuffer);
        if (this->m_vertexBuffer != 0) glDeleteBuffers(1, &this->m_vertexBuffer);
        if (this->m_vertexArray != 0)  glDeleteVertexArrays(1, &this->m_vertexArray);
    }

    void ObjectBuffers::bind() noexcept
    {
        glBindVertexArray(this->m_vertexArray);
    }
}