export module RenderSystem;

import std;

import Entity;
import Mesh;
import MeshRenderer;
import Renderer;
import Transform;

export namespace ikk
{
    struct RenderSystem
    {
        std::shared_ptr<IRenderer> renderer{};

        void operator()(const Entity& entity, const MeshRenderer& drawable) const noexcept
        {
            if (this->renderer == nullptr)
                return;

            if (const Transform2D* transform2D = entity.getComponent<Transform2D>(); transform2D != nullptr)
                drawable.material.vertexShader->setUniform("model", transform2D->getWorldMatrix());
            else if (const Transform3D* transform3D = entity.getComponent<Transform3D>(); transform3D != nullptr)
                drawable.material.vertexShader->setUniform("model", transform3D->getWorldMatrix());

            if (drawable.meshes != nullptr)
                for (const Mesh& mesh : *drawable.meshes)
                    this->renderer->draw(mesh, drawable.material);
        }
    };
}