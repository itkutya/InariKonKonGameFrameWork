export module RenderSystem;

import std;

import Entity;
import Mesh;
import MeshRenderer;
import Renderer;
import RenderQueue;
import Transform;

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
                    renderer.getRenderQueue().submit(
                        RenderQueue::Command
                            {
                                .id = entity.getID(),
                                .vertexBuffer = &drawable.mesh.getVertexBuffer(),
                                .indexBuffer = &drawable.mesh.getIndexBuffer(),
                                .vertexShader = &drawable.material.vertexShader,
                                .fragmentShader = &drawable.material.fragmentShader,

                                .texture = drawable.material.texture.has_value() == true ? &drawable.material.texture.value() : nullptr,
                            });
                });
        }
    };
}