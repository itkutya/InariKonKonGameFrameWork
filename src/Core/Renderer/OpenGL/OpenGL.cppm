module;

#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"

#include "glad/gl.h"

export module OpenGL;

import std;

import ObjectBuffers;
import ShaderProgram;
import TextureHandle;

import Color;
import DebugUtils;
import RenderQueue;
import NumericCasts;
import Log;
import Vector;
import Texture;

export namespace ikk
{
    //TODO: Multithread it later...
    class OpenGL final
    {
    public:
        OpenGL() noexcept;

        OpenGL(const OpenGL& other) noexcept;
        OpenGL(OpenGL&&) noexcept = default;

        OpenGL& operator=(const OpenGL& other) noexcept;
        OpenGL& operator=(OpenGL&&) noexcept = default;

        ~OpenGL() noexcept;

        [[nodiscard]] const RenderQueue& getRenderQueue() const noexcept;
        [[nodiscard]] RenderQueue& getRenderQueue() noexcept;

        //TODO: Add error handleing
        void create(GLFWwindow* window) noexcept;
        void destroy() noexcept;

        void resize(Vec2u size) noexcept;

        [[nodiscard]] bool beginFrame(const Color& clearColor) noexcept;
        void endFrame() noexcept;
        void presentFrame() noexcept;
    private:
        GLFWwindow* m_window{nullptr};
        RenderQueue m_renderQueue{};

        std::unordered_map<RenderQueue::Command::ID, ObjectBuffers> m_objectBuffers{};
        std::unordered_map<RenderQueue::Command::ID, ShaderProgram> m_shaderPrograms{};
        std::unordered_map<RenderQueue::Command::ID, TextureHandle> m_textures{};
    };
}

namespace ikk
{
    OpenGL::OpenGL() noexcept
    {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_DEPTH_BITS, 24);

        glfwWindowHint(GLFW_SAMPLES, 8);

        if (isDebugBuild() == true)
            glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
    }

    OpenGL::OpenGL(const OpenGL& other) noexcept
        : m_window(other.m_window), m_renderQueue(other.m_renderQueue)
    {
    }

    OpenGL& OpenGL::operator=(const OpenGL& other) noexcept
    {
        if (this != &other)
        {
            this->m_window = other.m_window;
            this->m_renderQueue = other.m_renderQueue;
        }
        return *this;
    }

    OpenGL::~OpenGL() noexcept
    {
        this->destroy();
    }

    const RenderQueue& OpenGL::getRenderQueue() const noexcept
    {
        return this->m_renderQueue;
    }

    RenderQueue& OpenGL::getRenderQueue() noexcept
    {
        return this->m_renderQueue;
    }

    void OpenGL::create(GLFWwindow* window) noexcept
    {
        this->m_window = window;
        glfwMakeContextCurrent(this->m_window);

        if (gladLoadGL(glfwGetProcAddress) == 0)
        {
            Log::Error("Failed to initialize OpenGL context.");
            this->m_window = nullptr;
            return;
        }

        std::int32_t width = 0, height = 0;
        glfwGetFramebufferSize(this->m_window, &width, &height);
        this->resize({ U32(width), U32(height) });

        if constexpr (isDebugBuild() == true)
        {
            glEnable(GL_DEBUG_OUTPUT);
            glDebugMessageCallback(
                [](GLenum, GLenum, GLuint, GLenum severity, GLsizei, const GLchar* message, const void*) noexcept
                {
                    switch (severity)
                    {
                    case GL_DEBUG_SEVERITY_HIGH:
                        Log::Critical("GL: {}", message);
                        break;
                    case GL_DEBUG_SEVERITY_MEDIUM:
                        Log::Error("GL: {}", message);
                        break;
                    case GL_DEBUG_SEVERITY_LOW:
                        Log::Warning("GL: {}", message);
                        break;
                    case GL_DEBUG_SEVERITY_NOTIFICATION: [[fallthrough]];
                    default:
                        Log::Info("GL: {}", message);
                        break;
                    }
                }, nullptr);
        }

        glfwSwapInterval(1);

        glEnable(GL_MULTISAMPLE);

        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        glClearDepth(1.0);
    }

    void OpenGL::destroy() noexcept
    {
        this->m_window = nullptr;
    }

    void OpenGL::resize(Vec2u size) noexcept
    {
        if (this->m_window == nullptr)
            return;

        glViewport(0, 0, I32(size.x()), I32(size.y()));
    }

    bool OpenGL::beginFrame(const Color& clearColor) noexcept
    {
        if (this->m_window == nullptr || glfwGetCurrentContext() != this->m_window)
            return false;

        glClearColor(
            F32(clearColor.r) / F32(std::numeric_limits<std::uint8_t>::max()),
            F32(clearColor.g) / F32(std::numeric_limits<std::uint8_t>::max()),
            F32(clearColor.b) / F32(std::numeric_limits<std::uint8_t>::max()),
            F32(clearColor.a) / F32(std::numeric_limits<std::uint8_t>::max()));
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return true;
    }

    void OpenGL::endFrame() noexcept
    {
        //TODO: Here you can sort them based on transparentness, and other stuff
        for (const RenderQueue::Command& command : this->m_renderQueue)
        {
            //TODO: IndexBuffer is optional
            if (command.id == RenderQueue::Command::InvalidID                       ||
                command.vertexBuffer == nullptr || command.indexBuffer == nullptr   ||
                command.vertexShader == nullptr || command.fragmentShader == nullptr)
                continue;

            {
                const auto [it, _] =
                    this->m_objectBuffers.try_emplace(command.id, *command.vertexBuffer, *command.indexBuffer);
                auto& [_, objectBuffer] = *it;
                objectBuffer.bind();
            }

            {
                const auto [it, _] =
                    this->m_shaderPrograms.try_emplace(command.id, *command.vertexShader, *command.fragmentShader);
                auto& [_, shaderProgram] = *it;
                shaderProgram.bind();

                for (const auto& [name, obj] : command.vertexShader->getUniformBuffers())
                    shaderProgram.setUniform(name, obj);
                for (const auto& [name, data] : command.vertexShader->getUniformBufferObjects())
                    shaderProgram.setUniformBufferObject(name, data);

                for (const auto& [name, obj] : command.fragmentShader->getUniformBuffers())
                    shaderProgram.setUniform(name, obj);
                for (const auto& [name, data] : command.fragmentShader->getUniformBufferObjects())
                    shaderProgram.setUniformBufferObject(name, data);
            }

            for (const Texture* texture : command.textures)
            {
                const auto [it, _] =
                    this->m_textures.try_emplace(command.id, *texture);
                auto& [_, textureHandle] = *it;
                textureHandle.bind();
            }

            if (command.indexBuffer->empty() == false)
                glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(command.indexBuffer->size()), GL_UNSIGNED_INT, nullptr);
            else
                glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(command.vertexBuffer->vertexCount()));
        }

        this->m_renderQueue.clear();
    }

    void OpenGL::presentFrame() noexcept
    {
        if (this->m_window != nullptr)
            glfwSwapBuffers(this->m_window);
    }
}