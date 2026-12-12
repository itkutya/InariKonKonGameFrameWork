export module VulkanMesh;

//TODO: Put this in Vulkan
// template<ShaderType T>
// std::expected<std::vector<std::uint32_t>, Error> Shader<T>::convertToSPIRV() const noexcept
// {
//     const shaderc::Compiler compiler{};
//     shaderc::CompileOptions options{};
//     options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_4);
//     options.SetOptimizationLevel(shaderc_optimization_level_performance);
//
//     shaderc_shader_kind kind{};
//     switch (this->m_type)
//     {
//         case ShaderType::Vertex:      kind = shaderc_glsl_vertex_shader;   break;
//         case ShaderType::Fragment:    kind = shaderc_glsl_fragment_shader; break;
//         default: return std::unexpected(Error{"Unsupported shader type"});
//     }
//
//     const shaderc::SpvCompilationResult module = compiler.CompileGlslToSpv(this->m_source, kind, this->m_path.string().c_str(), options);
//     if (module.GetCompilationStatus() != shaderc_compilation_status_success)
//         return std::unexpected(Error{ module.GetErrorMessage() });
//
//     return std::vector<std::uint32_t>{ module.begin(), module.end() };
// }
