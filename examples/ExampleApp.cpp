import InariKonKon;

//TODO: After rendering is done DO THE SERIALIZATION!!!
// - App settings, like version and other stuff
// - Window settings, like size, mode, etc...
// - Other user defined settings

// - Add framebuffers
// - Add basic shaders and post processing effects
// - etc...

namespace
{
    struct TestScene : ikk::IScene
    {
        ikk::Application* app = nullptr;

        ikk::EntityManager entityManager{};

        ikk::Camera camera{};

        std::vector<ikk::Entity> modelEntities{};

        explicit TestScene(ikk::Application* app) noexcept
            : app{app}
        {
            this->camera = ikk::Camera{this->entityManager.getEntityCreationKey(),
                ikk::Vec3f{0.0f, 1.0f, 5.0f}, ikk::EulerAngles{ .yaw = ikk::Degree{ .value = 180.f } }};

            const std::expected<ikk::Model, ikk::Error> model =
                ikk::Model::createFromFile("assets/blue_archivekasumizawa_miyu/scene.gltf", "assets/blue_archivekasumizawa_miyu/textures/");
            if (model.has_value() == false)
                return;

            for (const ikk::Mesh& mesh : model->getMeshes())
            {
                ikk::VertexShader vertexShader = ikk::VertexShader{std::string_view{R"(
                    #version 460 core

                    layout (location = 0) in vec3 aPosition;
                    layout (location = 1) in vec3 aNormal;
                    layout (location = 2) in vec4 aColor;
                    layout (location = 3) in vec2 aTexCoords;

                    out vec2 TexCoords;

                    layout (std140) uniform Matrices
                    {
                        mat4 projection;
                        mat4 view;
                    };

                    void main()
                    {
                        TexCoords = aTexCoords;
                        gl_Position = projection * view * vec4(aPosition, 1.0);
                    })"}};

                ikk::FragmentShader fragmentShader = ikk::FragmentShader{std::string_view{R"(
                    #version 460 core

                    out vec4 FragColor;

                    in vec2 TexCoords;

                    uniform sampler2D uTexture;

                    void main()
                    {
                        FragColor = texture(uTexture, TexCoords);
                    })"}};

                fragmentShader.setUniform("uTexture", 0);

                ikk::Material material
                    {
                        .vertexShader = vertexShader,
                        .fragmentShader = fragmentShader
                    };

                material.textures.append_range(model->getTextures(mesh));

                ikk::Entity entity = this->entityManager.createEntity();
                entity.addComponent<ikk::MeshRenderer>(ikk::MeshRenderer
                    {
                        .mesh = mesh,
                        .material = std::move(material)
                    });

                this->modelEntities.emplace_back(std::move(entity));
            }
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

            //TODO: something better then this...
            this->modelEntities.front().getComponent<ikk::MeshRenderer>()->material.vertexShader.setUniformBufferObject("Matrices", matrices);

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
