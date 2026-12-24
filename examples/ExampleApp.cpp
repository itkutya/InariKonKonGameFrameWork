import InariKonKon;

//TODO: After rendering is done DO THE SERIALIZATION!!!
// - App settings, like version and other stuff
// - Window settings, like size, mode, etc...
// - Other user defined settings

namespace
{
    struct TestScene : ikk::IScene
    {
        ikk::Application* app = nullptr;

        ikk::EntityManager entityManager{};

        ikk::Entity simpleQuad{};
        ikk::Camera camera{};

        explicit TestScene(ikk::Application* app) noexcept
            : app{app}
        {
            this->simpleQuad = this->entityManager.createEntity();
            this->camera = ikk::Camera{this->entityManager.getEntityCreationKey(), ikk::Vec3f{0.f, 0.f, -15.f}};

            std::expected<ikk::Texture, ikk::Error> texture = ikk::Texture::createFromFile("assets/textures/hatsune-miku-colourful-stage.jpg");
            if (texture.has_value() == false)
                return;

            ikk::Mesh mesh
                {
                    ikk::VertexBuffer
                        {
                            ikk::vertex(ikk::Position2D{ -1.f, -1.f }, ikk::UV{0.f, 0.f}),
                            ikk::vertex(ikk::Position2D{  1.f, -1.f }, ikk::UV{1.f, 0.f}),
                            ikk::vertex(ikk::Position2D{  1.f,  1.f }, ikk::UV{1.f, 1.f}),
                            ikk::vertex(ikk::Position2D{ -1.f,  1.f }, ikk::UV{0.f, 1.f})
                        },
                    ikk::IndexBuffer
                        {
                            0, 1, 2,
                            2, 3, 0
                        },
                };
            ikk::Material material
                {
                    .vertexShader = ikk::VertexShader{std::string_view(R"(
                        #version 460 core

                        layout (location = 0) in vec2 inPosition;
                        layout (location = 1) in vec2 inTextureCoord;

                        out vec2 outTextureCoord;

                        layout (std140) uniform Matrices
                        {
                            mat4 projection;
                            mat4 view;
                        };

                        uniform mat3 model;

                        void main()
                        {
                            vec3 position = model * vec3(inPosition, 1.0);
                            gl_Position = projection * view * vec4(position.xy, 0.0, 1.0);
                            outTextureCoord = inTextureCoord;
                        })")},
                    .fragmentShader = ikk::FragmentShader{std::string_view(R"(
                        #version 460 core

                        layout (location = 0) out vec4 FragColor;

                        in vec2 outTextureCoord;

                        uniform sampler2D utexture;

                        void main()
                        {
                            FragColor = texture(utexture, outTextureCoord);
                        })")},
                    .texture = std::move(texture.value())
                };
            this->simpleQuad.addComponent<ikk::MeshRenderer>(std::move(mesh), std::move(material));
            this->simpleQuad.addComponent<ikk::Transform2D>(ikk::Vec2f{0.f, -1.f});
        }

        void onCreate() noexcept override
        {
            ikk::Log::Info("Scene created!");
        }

        void onDestroy() noexcept override
        {
            ikk::Log::Info("Scene destroyed!");
        }

        void onEnter() noexcept override
        {
            ikk::Log::Info("Scene entered!");
        }

        void onExit() noexcept override
        {
            ikk::Log::Info("Scene exited!");
        }

        void onEvent([[maybe_unused]] const ikk::Event& event) noexcept override
        {
        }

        void onUpdate(const ikk::Time& dt) noexcept override
        {
            const float deltaTimeAsSeconds = dt.toDuration<std::chrono::duration<float>>().count();
            constexpr float speed = 100.f;
            this->simpleQuad.getComponent<ikk::Transform2D>()->rotateGlobal(ikk::Degree{ .value = deltaTimeAsSeconds * speed });
            this->simpleQuad.getComponent<ikk::Transform2D>()->translateLocal(ikk::Vec2f{ deltaTimeAsSeconds * 5.f, 0.f });
        }

        void onRender(ikk::RendererVariant& renderer) noexcept override
        {
            struct Matrices
            {
                ikk::Mat4x4f projection{};
                ikk::Mat4x4f view{};
            };

            const Matrices matrices
                {
                    .projection = this->camera.getProjectionMatrix(this->app->getWindow().getAspectRatio()),
                    .view = this->camera.getViewMatrix()
                };
            this->simpleQuad.getComponent<ikk::MeshRenderer>()->material.vertexShader.setUniformBufferObject("Matrices", matrices);

            this->simpleQuad.getComponent<ikk::MeshRenderer>()->material.vertexShader.setUniform("model",
                this->simpleQuad.getComponent<ikk::Transform2D>()->getWorldMatrix());

            this->entityManager.update(ikk::RenderSystem{ .renderer = &renderer });
        }
    };
}

int main()
{
    try
    {
        auto [major, minor, patch] = ikk::getProjectVersion();
        ikk::Log::Info("InariKonKon v{}.{}.{}", major, minor, patch);

        constexpr ikk::Application::CreateSettings appSettings
            {
                .windowSettings = { .clearColor = ikk::Color{ 0x05, 0x0A, 0x1F }, .title = u8"日本", .size = ikk::Vec2u{ 1280u, 720u } },
                .version = { .major = 0, .minor = 0, .patch = 2 },
                .renderer = ikk::TypeIdentity<ikk::OpenGL>{}
            };

        if (std::optional<ikk::Application> app = ikk::Application::create(appSettings);
            app.has_value() == true)
        {
            constexpr ikk::IScene::CreateOptions sceneOptions
                {
                    .name = "TestScene",
                    .replaceActiveScene = true
                };

            app->getSceneManager().createScene<TestScene>(sceneOptions, &app.value());
            app->run();
        }
    }
    catch (...)
    {
        ikk::Log::Critical("Unrecoverable error had occurred.");
    }
}
