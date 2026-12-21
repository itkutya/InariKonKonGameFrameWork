import InariKonKon;

constexpr std::string_view vertexSource = R"(
    #version 460 core

    layout(location = 0) in vec3 position;
    layout(location = 1) in vec3 normal;
    layout(location = 2) in vec4 color;
    layout(location = 3) in vec2 texCoord;

    layout(location = 0) out vec3 fragmentNormal;
    layout(location = 1) out vec4 fragmentColor;

    layout(std140) uniform Matrices
    {
        mat4 projection;
        mat4 view;
    };

    uniform mat4 model;

    void main()
    {
        mat3 normalMatrix = mat3(transpose(inverse(model)));

        gl_Position = projection * view * model * vec4(position, 1.0);

        fragmentNormal = normalize(normalMatrix * normal);
        fragmentColor = color;
    })";

constexpr std::string_view fragmentSource = R"(
    #version 460 core

    layout(location = 0) in vec3 fragmentNormal;
    layout(location = 1) in vec4 fragmentColor;

    layout(location = 0) out vec4 outColor;

    void main()
    {
        vec3 normal = normalize(fragmentNormal);

        vec3 lightDirection = normalize(vec3(-1.4, -1.7, 1.0));

        float diffuse = max(dot(normal, lightDirection), 0.0);

        float ambient = 0.30;
        float lighting = ambient + (1.0 - ambient) * diffuse;

        outColor = vec4(fragmentColor.rgb * lighting, fragmentColor.a);
    })";

struct TestScene : public ikk::IScene
{
    ikk::Application* app = nullptr;

    ikk::EntityManager entityManager{};

    ikk::Entity entity{};
    ikk::Model model{};
    ikk::Material material{};

    ikk::Camera camera{};

    ikk::VertexShader vertexShader{vertexSource};
    ikk::FragmentShader fragmentShader{fragmentSource};

    explicit TestScene(ikk::Application* app) noexcept
        : app{app}
    {
    }

    void onCreate() noexcept override
    {
        ikk::Log::Info("Scene created!");

        if (std::expected<ikk::Model, ikk::Error> value =
            ikk::Model::create(this->entityManager.getEntityCreationKey(), "assets/blue_archivekasumizawa_miyu/scene.gltf");
            value.has_value() == true)
        {
            this->model = std::move(value.value());
        }

        material.vertexShader = &vertexShader;
        material.fragmentShader = &fragmentShader;

        entity = this->entityManager.createEntity();

        entity.addComponent<ikk::MeshRenderer>(&model.getMeshes(), material);

        ikk::Transform3D transform{ikk::Vec3f{ 0.f, -1.f, 5.f }, ikk::EulerAngles{.yaw = ikk::Degree{180.f}}};
        transform.addChild(model.getTransform());
        entity.addComponent<ikk::Transform3D>(transform);

        this->camera = ikk::Camera{this->entityManager.getEntityCreationKey()};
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

    void onEvent(const ikk::Event&) noexcept override
    {
    }

    void onUpdate(const ikk::Time& dt) noexcept override
    {
        const float deltaSeconds = dt.toDuration<std::chrono::duration<float>>().count();
        this->entity.getComponent<ikk::Transform3D>()->rotateGlobal(ikk::Vec3f::Y(), ikk::Degree{deltaSeconds * 10.f});
    }

    void onRender(const std::shared_ptr<ikk::IRenderer>& renderer) noexcept override
    {
        //TODO: Add this to the camera class (?)
        struct Matrices
        {
            ikk::Mat4x4f projection{};
            ikk::Mat4x4f view{};
        };

        const auto proj = this->camera.getProjectionMatrix(app->getWindow().getAspectRatio());
        const auto view = this->camera.getViewMatrix();
        vertexShader.setUniformBufferObject("Matrices", Matrices
            {
                .projection = proj,
                .view = view
            });

        const ikk::Mat4x4f model = this->entity.getComponent<ikk::Transform3D>()->getWorldMatrix();
        vertexShader.setUniform("model", model);

        this->entityManager.update(ikk::RenderSystem{ .renderer = renderer });
    }
};

int main()
{
    auto [major, minor, patch] = ikk::getProjectVersion();
    ikk::Log::Info("InariKonKon v{}.{}.{}", major, minor, patch);

    constexpr ikk::Application::CreateSettings appSettings
        {
            .windowSettings = { .clearColor = ikk::Color{ 0x18, 0x18, 0x1B }, .title = u8"日本", .size = ikk::Vec2u{ 500u, 500u } },
            .version = { .major = 0, .minor = 0, .patch = 1 },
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