export module MeshRenderer;

import std;

import Material;
import Mesh;

export namespace ikk
{
    struct MeshRenderer
    {
        const std::vector<Mesh>* meshes = nullptr;
        Material material{};
    };
}