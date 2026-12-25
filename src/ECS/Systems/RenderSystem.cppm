export module RenderSystem;

import std;

import Entity;
import Mesh;
import MeshRenderer;
import Renderer;
import RenderQueue;
import Transform;
import Texture;

export namespace ikk
{
    struct RenderSystem
    {
        RendererVariant* renderer = nullptr;

        //TODO:
        // if a camera is set perform culling... or something...

        void operator()(const Entity& entity, const MeshRenderer& drawable) const noexcept
        {
            this->renderer->visit(
                [&entity, &drawable](auto& renderer) noexcept
                {
                    RenderQueue::Command command
                            {
                                .id = entity.getID(),
                                .vertexBuffer = &drawable.mesh.getVertexBuffer(),
                                .indexBuffer = &drawable.mesh.getIndexBuffer(),
                                .vertexShader = &drawable.material.vertexShader,
                                .fragmentShader = &drawable.material.fragmentShader,
                            };

                    for (const Texture& texture : drawable.material.textures)
                        command.textures.emplace_back(&texture);

                    renderer.getRenderQueue().submit(std::move(command));
                });
        }
    };
}