module;

#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"

export module Application;

import std;

import Event;
import EventManager;
import JoystickManager;
import NonCopyable;
import Renderer;
import Scene;
import SceneManager;
import Stopwatch;
import Time;
import TypeUtils;
import Vector;
import Version;
import Window;

export namespace ikk
{
    class [[nodiscard]] Application final : NonCopyable
    {
    public:
        template<RendererType T>
        struct CreateSettings final
        {
            Window::Settings windowSettings = {};
            Version version = { .major = 0, .minor = 0, .patch = 0 };
            TypeIdentity<T> renderer = {};
        };

        template<RendererType T>
        [[nodiscard]] static std::optional<Application> create(const CreateSettings<T>& settings) noexcept;

        Application(Application&&) noexcept = default;
        Application& operator=(Application&&) noexcept = delete;

        ~Application() noexcept = default;

        void run() noexcept;
        void quit() noexcept;

        [[nodiscard]] const Version& getVersion() const noexcept;

        [[nodiscard]] const Window& getWindow() const noexcept;
        [[nodiscard]] Window& getWindow() noexcept;

        [[nodiscard]] const SceneManager& getSceneManager() const noexcept;
        [[nodiscard]] SceneManager& getSceneManager() noexcept;
    private:
        class GLFWRunTime final : NonCopyable
        {
        public:
            GLFWRunTime() noexcept;

            GLFWRunTime(GLFWRunTime&& other) noexcept;
            GLFWRunTime& operator=(GLFWRunTime&& other) noexcept;

            ~GLFWRunTime() noexcept;

            void reset() noexcept;

            [[nodiscard]] bool isValid() const noexcept;
        private:
            bool m_active = false;
        };

        GLFWRunTime m_glfwRuntime{};
        Stopwatch m_deltaTimeClock{};
        SceneManager m_sceneManager{};
        Version m_version{};
        JoystickManager m_joystickManager{};

        Window m_window;

        template<RendererType T>
        explicit Application(GLFWRunTime&& glfwRunTime, const CreateSettings<T>& settings) noexcept;

        void handleEvents(IScene& scene) noexcept;
        void update(IScene& scene) noexcept;
        void render(IScene& scene) noexcept;
    };
}

namespace ikk
{
    template<RendererType T>
    std::optional<Application> Application::create(const CreateSettings<T>& settings) noexcept
    {
        try
        {
            GLFWRunTime glfwRunTime{};

            if (glfwRunTime.isValid() == false)
                return std::nullopt;

            Application app{std::move(glfwRunTime), settings};
            return std::optional{std::move(app)};
        }
        catch (...)
        {
            return std::nullopt;
        }
    }

    void Application::run() noexcept
    {
        this->m_deltaTimeClock.start();

        while (this->m_window.shouldClose() == false)
        {
            this->m_sceneManager.update();
            this->m_window.pollEvents();

            if (const std::optional<std::reference_wrapper<IScene>> activeScene = this->m_sceneManager.getActiveScene();
                activeScene.has_value() == true)
            {
                IScene& scene = activeScene->get();
                this->handleEvents(scene);
                this->update(scene);
                this->render(scene);
            }
        }

        this->quit();
    }

    void Application::quit() noexcept
    {
        this->m_window.destroy();
        this->m_glfwRuntime.reset();
    }

    const Version& Application::getVersion() const noexcept
    {
        return this->m_version;
    }

    const Window& Application::getWindow() const noexcept
    {
        return this->m_window;
    }

    Window& Application::getWindow() noexcept
    {
        return this->m_window;
    }

    const SceneManager& Application::getSceneManager() const noexcept
    {
        return this->m_sceneManager;
    }

    SceneManager& Application::getSceneManager() noexcept
    {
        return this->m_sceneManager;
    }

    Application::GLFWRunTime::GLFWRunTime() noexcept
    {
        glfwInitHint(GLFW_JOYSTICK_HAT_BUTTONS, GLFW_FALSE);
        if (glfwInit() == GLFW_TRUE)
            this->m_active = true;
    }

    Application::GLFWRunTime::GLFWRunTime(GLFWRunTime&& other) noexcept
        : m_active(std::exchange(other.m_active, false))
    {
    }

    Application::GLFWRunTime& Application::GLFWRunTime::operator=(GLFWRunTime&& other) noexcept
    {
        if (this != &other)
        {
            this->reset();
            this->m_active = std::exchange(other.m_active, false);
        }
        return *this;
    }

    Application::GLFWRunTime::~GLFWRunTime() noexcept
    {
        this->reset();
    }

    void Application::GLFWRunTime::reset() noexcept
    {
        if (const bool value = std::exchange(this->m_active, false); value == true)
            glfwTerminate();
    }

    bool Application::GLFWRunTime::isValid() const noexcept
    {
        return this->m_active;
    }

    template<RendererType T>
    Application::Application(GLFWRunTime&& glfwRunTime, const CreateSettings<T>& settings) noexcept
        : m_glfwRuntime(std::move(glfwRunTime)), m_version(settings.version), m_window(settings.windowSettings, settings.renderer)
    {
    }

    void Application::handleEvents(IScene& scene) noexcept
    {
        EventManager& eventManager = this->m_window.getEventManager();

        std::vector<Event> joystickEvents = this->m_joystickManager.getJoystickEvents();
        eventManager.push_range(std::move(joystickEvents));

        for (const Event& event : eventManager)
        {
            this->m_joystickManager.handleEvent(event);

            event.visit([this](const WindowEvent::FramebufferResized& e) noexcept
                {
                    this->m_window.getRenderer().visit([&e](auto& renderer) noexcept
                        {
                            renderer.resize(Vec2u{e.width, e.height});
                        });
                });

            scene.onEvent(event);
        }

        eventManager.clear();
    }

    void Application::update(IScene& scene) noexcept
    {
        const Time dt = this->m_deltaTimeClock.restart();
        scene.onUpdate(dt);
    }

    void Application::render(IScene& scene) noexcept
    {
        this->m_window.getRenderer().visit([this, &scene](auto& renderer) noexcept
            {
                if (renderer.beginFrame(this->m_window.getClearColor()) == true)
                {
                    scene.onRender(this->m_window.getRenderer());
                    renderer.endFrame();
                    renderer.presentFrame();
                }
            });
    }
}