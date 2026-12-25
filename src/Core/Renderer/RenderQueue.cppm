export module RenderQueue;

import std;

import VertexBuffer;
import IndexBuffer;
import Shader;
import Texture;

export namespace ikk
{
    enum struct RenderPhase : std::uint8_t
    {
        Opaque, Transparent, UI
    };

    class RenderQueue final
    {
    public:
        struct Command
        {
            using ID = std::uint64_t;

            inline static constexpr ID InvalidID = std::numeric_limits<ID>::max();

            ID id = InvalidID;
            const VertexBuffer* vertexBuffer = nullptr;
            const IndexBuffer* indexBuffer = nullptr;
            const VertexShader* vertexShader = nullptr;
            const FragmentShader* fragmentShader = nullptr;

            std::vector<const Texture*> textures{};
            //TODO: Rest...
        };

        using QueueType = std::vector<RenderQueue::Command>;

        RenderQueue() noexcept = default;

        RenderQueue(const RenderQueue&) noexcept = default;
        RenderQueue(RenderQueue&&) noexcept = default;

        RenderQueue& operator=(const RenderQueue&) noexcept = default;
        RenderQueue& operator=(RenderQueue&&) noexcept = default;

        ~RenderQueue() noexcept = default;

        void submit(RenderQueue::Command renderCommand) noexcept;

        void clear() noexcept;

        [[nodiscard]] QueueType::const_iterator begin() const noexcept;
        [[nodiscard]] QueueType::const_iterator end() const noexcept;

        [[nodiscard]] QueueType::iterator begin() noexcept;
        [[nodiscard]] QueueType::iterator end() noexcept;
    private:
        QueueType m_renderCommands{};
    };
}

namespace ikk
{
    void RenderQueue::submit(RenderQueue::Command renderCommand) noexcept
    {
        this->m_renderCommands.emplace_back(renderCommand);
    }

    void RenderQueue::clear() noexcept
    {
        this->m_renderCommands.clear();
    }

    std::vector<RenderQueue::Command>::const_iterator RenderQueue::begin() const noexcept
    {
        return this->m_renderCommands.begin();
    }

    std::vector<RenderQueue::Command>::const_iterator RenderQueue::end() const noexcept
    {
        return this->m_renderCommands.end();
    }

    std::vector<RenderQueue::Command>::iterator RenderQueue::begin() noexcept
    {
        return this->m_renderCommands.begin();
    }

    std::vector<RenderQueue::Command>::iterator RenderQueue::end() noexcept
    {
        return this->m_renderCommands.end();
    }
}