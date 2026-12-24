export module Material;

import std;

import Shader;
import Texture;

export namespace ikk
{
    struct Material
    {
        VertexShader vertexShader{};
        FragmentShader fragmentShader{};

        //TODO: Multiple textures
        std::optional<Texture> texture{};
    };
}