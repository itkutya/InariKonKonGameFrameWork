module;

#include "glad/gl.h"

export module ShaderProgram;

import std;

import Buffer;
import Log;
import Matrix;

import Shader;

export namespace ikk
{
    class UniformBufferObject
    {
    public:
        UniformBufferObject() noexcept = default;

        UniformBufferObject(const UniformBufferObject&) noexcept = delete;
        UniformBufferObject(UniformBufferObject&& other) noexcept;

        UniformBufferObject& operator=(const UniformBufferObject&) noexcept = delete;
        UniformBufferObject& operator=(UniformBufferObject&& other) noexcept;

        ~UniformBufferObject() noexcept;

        [[nodiscard]] bool upload(std::span<const std::byte> data) noexcept;
        void bind(GLuint binding) const noexcept;
    private:
        GLuint m_buffer = 0;
        std::size_t m_size = 0;
    };

    class ShaderProgram
    {
    public:
        ShaderProgram() noexcept = default;
        ShaderProgram(const Shader<ShaderType::Vertex>& vertexShader, const Shader<ShaderType::Fragment>& fragmentShader) noexcept;

        ShaderProgram(const ShaderProgram&) noexcept = delete;
        ShaderProgram(ShaderProgram&& other) noexcept;

        ShaderProgram& operator=(const ShaderProgram&) noexcept = delete;
        ShaderProgram& operator=(ShaderProgram&& other) noexcept;

        ~ShaderProgram() noexcept;

        void bind() noexcept;

        [[nodiscard]] bool isValid() const noexcept;

        void setUniform(const std::string& name, const std::pair<Buffer, Buffer::Descriptor>& data) noexcept;
        void setUniformBufferObject(const std::string& name, std::span<const std::byte> data) noexcept;
    private:
        GLuint m_shaderProgram = 0;
        std::unordered_map<std::string, UniformBufferObject> m_uniformBufferObjects{};
        std::unordered_map<std::string, GLint> m_uniformLocations{};
        std::unordered_map<std::string, GLuint> m_uniformBlockIndices{};
    };
}

namespace ikk
{
    UniformBufferObject::UniformBufferObject(UniformBufferObject&& other) noexcept
        : m_buffer(std::exchange(other.m_buffer, 0)),
          m_size(std::exchange(other.m_size, 0))
    {
    }

    UniformBufferObject& UniformBufferObject::operator=(UniformBufferObject&& other) noexcept
    {
        if (this != &other)
        {
            if (m_buffer != 0)
                glDeleteBuffers(1, &m_buffer);
            m_buffer = std::exchange(other.m_buffer, 0);
            m_size = std::exchange(other.m_size, 0);
        }
        return *this;
    }

    UniformBufferObject::~UniformBufferObject() noexcept
    {
        if (m_buffer != 0)
            glDeleteBuffers(1, &m_buffer);
    }

    bool UniformBufferObject::upload(std::span<const std::byte> data) noexcept
    {
        if (data.empty() || data.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()))
            return false;

        if (m_buffer == 0)
            glGenBuffers(1, &m_buffer);

        if (m_buffer == 0)
            return false;

        glBindBuffer(GL_UNIFORM_BUFFER, m_buffer);
        if (m_size == data.size())
            glBufferSubData(GL_UNIFORM_BUFFER, 0, static_cast<GLsizeiptr>(data.size()), data.data());
        else
        {
            glBufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(data.size()), data.data(), GL_DYNAMIC_DRAW);
            m_size = data.size();
        }
        return true;
    }

    void UniformBufferObject::bind(GLuint binding) const noexcept
    {
        if (m_buffer != 0)
            glBindBufferBase(GL_UNIFORM_BUFFER, binding, m_buffer);
    }

    ShaderProgram::ShaderProgram(const Shader<ShaderType::Vertex>& vertexShader, const Shader<ShaderType::Fragment>& fragmentShader) noexcept
    {
        const auto compile = [](GLenum type, const char* source) noexcept
        {
            const GLuint shader = glCreateShader(type);
            if (shader == 0)
            {
                Log::Error("OpenGL failed to create shader.");
                return GLuint{0};
            }
            glShaderSource(shader, 1, &source, nullptr);
            glCompileShader(shader);

            GLint compiled = GL_FALSE;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
            if (compiled == GL_FALSE)
            {
                GLint length = 0;
                glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

                std::vector<GLchar> log(static_cast<std::size_t>(length));
                glGetShaderInfoLog(shader, length, nullptr, log.data());
                Log::Error("OpenGL shader compilation failed: {}", log.data());

                glDeleteShader(shader);
                return GLuint{0};
            }
            return shader;
        };

        const GLuint vert = vertexShader.getSource().empty() ? 0 : compile(GL_VERTEX_SHADER, vertexShader.getSource().c_str());
        const GLuint frag = fragmentShader.getSource().empty() ? 0 : compile(GL_FRAGMENT_SHADER, fragmentShader.getSource().c_str());

        if (vert != 0 && frag != 0)
        {
            this->m_shaderProgram = glCreateProgram();
            glAttachShader(this->m_shaderProgram, vert);
            glAttachShader(this->m_shaderProgram, frag);
            glLinkProgram(this->m_shaderProgram);

            GLint linked = GL_FALSE;
            glGetProgramiv(this->m_shaderProgram, GL_LINK_STATUS, &linked);
            if (linked == GL_FALSE)
            {
                GLint length = 0;
                glGetProgramiv(this->m_shaderProgram, GL_INFO_LOG_LENGTH, &length);

                std::vector<GLchar> log(static_cast<std::size_t>(length));
                glGetProgramInfoLog(this->m_shaderProgram, length, nullptr, log.data());
                Log::Error("OpenGL shader link failed: {}", log.data());

                glDeleteProgram(this->m_shaderProgram);
                this->m_shaderProgram = 0;
            }
        }

        glDeleteShader(vert);
        glDeleteShader(frag);
    }

    ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
        : m_shaderProgram(std::exchange(other.m_shaderProgram, 0))
    {
    }

    ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept
    {
        if (this != &other)
        {
            if (m_shaderProgram != 0)
                glDeleteProgram(m_shaderProgram);
            this->m_shaderProgram = std::exchange(other.m_shaderProgram, 0);
        }
        return *this;
    }

    ShaderProgram::~ShaderProgram() noexcept
    {
        if (this->m_shaderProgram != 0)
        {
            glDeleteProgram(this->m_shaderProgram);
            this->m_shaderProgram = 0;
        }
    }

    void ShaderProgram::bind() noexcept
    {
        if (m_shaderProgram != 0)
            glUseProgram(this->m_shaderProgram);
    }

    bool ShaderProgram::isValid() const noexcept
    {
        return this->m_shaderProgram != 0;
    }

    void ShaderProgram::setUniform(const std::string& name, const std::pair<Buffer, Buffer::Descriptor>& data) noexcept
    {
        if (m_shaderProgram == 0)
            return;

        const auto value = data.first.get<Mat4x4f>(data.second);
        if (!value)
            return;

        glUseProgram(m_shaderProgram);
        auto locationIt = m_uniformLocations.find(name);
        if (locationIt == m_uniformLocations.end())
            locationIt = m_uniformLocations.emplace(name, glGetUniformLocation(m_shaderProgram, name.c_str())).first;
        const GLint location = locationIt->second;
        if (location < 0)
            return;

        glUniformMatrix4fv(location, 1, GL_FALSE, &(*value)[0, 0]);
    }

    void ShaderProgram::setUniformBufferObject(const std::string& name, std::span<const std::byte> data) noexcept
    {
        if (m_shaderProgram == 0 || data.empty())
            return;

        auto blockIt = m_uniformBlockIndices.find(name);
        if (blockIt == m_uniformBlockIndices.end())
        {
            blockIt = m_uniformBlockIndices.emplace(name, glGetUniformBlockIndex(m_shaderProgram, name.c_str())).first;
            if (blockIt->second != GL_INVALID_INDEX)
                glUniformBlockBinding(m_shaderProgram, blockIt->second, blockIt->second);
        }
        const GLuint blockIndex = blockIt->second;
        if (blockIndex == GL_INVALID_INDEX)
            return;

        try
        {
            UniformBufferObject& buffer = m_uniformBufferObjects[name];
            if (buffer.upload(data))
            {
                buffer.bind(blockIndex);
            }
            else
                Log::Error("Failed to upload uniform buffer object '{}'.", name);
        }
        catch (...)
        {
            Log::Error("Failed to create uniform buffer object '{}'.", name);
        }
    }
}
