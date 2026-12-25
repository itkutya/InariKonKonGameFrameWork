module;

#include "glad/gl.h"

export module TextureHandle;

import std;

import Texture;

export namespace ikk
{
    class TextureHandle
    {
    public:
        explicit TextureHandle(const Texture& texture) noexcept;

        TextureHandle(const TextureHandle&) noexcept = delete;
        TextureHandle(TextureHandle&&) noexcept = default;

        TextureHandle& operator=(const TextureHandle&) noexcept = delete;
        TextureHandle& operator=(TextureHandle&&) noexcept = default;

        ~TextureHandle() noexcept;

        void bind() noexcept;
    private:
        GLuint m_id = GL_INVALID_VALUE;
        std::uint8_t m_index = 0;
    };
}

namespace ikk
{
    TextureHandle::TextureHandle(const Texture& texture) noexcept
    {
        glGenTextures(1, &this->m_id);
        glBindTexture(GL_TEXTURE_2D, this->m_id);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        switch (texture.channels())
        {
        case 1:
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, static_cast<GLsizei>(texture.width()), static_cast<GLsizei>(texture.height()),
                                        0, GL_R8, GL_UNSIGNED_BYTE, texture.pixels().data());
            break;
        case 2:
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RG, static_cast<GLsizei>(texture.width()), static_cast<GLsizei>(texture.height()),
                                        0, GL_RG, GL_UNSIGNED_BYTE, texture.pixels().data());
            break;
        case 3:
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, static_cast<GLsizei>(texture.width()), static_cast<GLsizei>(texture.height()),
                                        0, GL_RGB, GL_UNSIGNED_BYTE, texture.pixels().data());
            break;
        case 4:
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, static_cast<GLsizei>(texture.width()), static_cast<GLsizei>(texture.height()),
                                        0, GL_RGBA, GL_UNSIGNED_BYTE, texture.pixels().data());
            break;
        default:
            //TODO:
            break;
        }

        glGenerateMipmap(GL_TEXTURE_2D);

        glBindTexture(GL_TEXTURE_2D, 0);
    }

    TextureHandle::~TextureHandle() noexcept
    {
        if (this->m_id != 0) glDeleteTextures(1, &this->m_id);
        this->m_id = 0;
    }

    void TextureHandle::bind() noexcept
    {
        glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + this->m_index));
        glBindTexture(GL_TEXTURE_2D, this->m_id);
    }
}