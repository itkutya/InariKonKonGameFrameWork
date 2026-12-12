export module Material;

import Shader;

export namespace ikk
{
    struct Material
    {
        Shader<ShaderType::Vertex>* vertexShader = nullptr;
        Shader<ShaderType::Fragment>* fragmentShader = nullptr;
    };
}
