export module Mesh;

import std;

import VertexBuffer;

export namespace ikk
{
    using IndexBuffer = std::vector<std::uint32_t>;

    //TODO: load mesh from file
    struct Mesh
    {
        VertexBuffer vertexBuffer{};
        IndexBuffer indexBuffer{};
    };

    //TODO:
    // ResourceLoader impl...
}
