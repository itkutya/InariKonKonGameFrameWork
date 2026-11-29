export module RenderSystem;

import MeshRenderer;
import Transform;
import Renderer;
import Entity;

export namespace ikk
{
    struct RenderSystem
    {
        IRenderer* renderer = nullptr;

        void operator()(const Entity& entity, const MeshRenderer& drawable) const noexcept
        {
            if (this->renderer == nullptr)
                return;

            if (const Transform2D* transform2D = entity.getComponent<Transform2D>(); transform2D != nullptr)
                drawable.material.vertexShader->setUniform("model", transform2D->getWorldMatrix());
            else if (const Transform3D* transform3D = entity.getComponent<Transform3D>(); transform3D != nullptr)
                drawable.material.vertexShader->setUniform("model", transform3D->getWorldMatrix());

            this->renderer->draw(drawable.mesh, drawable.material);
        }
    };
}