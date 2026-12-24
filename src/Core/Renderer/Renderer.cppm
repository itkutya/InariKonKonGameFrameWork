module;

#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h"

export module Renderer;

import std;

import Color;
import RenderQueue;
import Vector;

import OpenGL;
//TODO: Vulkan

export namespace ikk
{
    template<class T>
    concept RendererType = std::is_nothrow_default_constructible_v<T>
        && std::is_nothrow_copy_constructible_v<T>
        && std::is_nothrow_copy_assignable_v<T>
        && std::is_nothrow_move_constructible_v<T>
        && std::is_nothrow_move_assignable_v<T>
        && requires (T& renderer, Vec2u size, GLFWwindow* window, const Color& color)
        {
            { renderer.getRenderQueue() } noexcept -> std::same_as<RenderQueue&>;

            { const_cast<const T&>(renderer).getRenderQueue() } noexcept -> std::same_as<const RenderQueue&>;

            { renderer.resize(size) } noexcept -> std::same_as<void>;

            { renderer.create(window) } noexcept -> std::same_as<void>;
            { renderer.destroy() } noexcept -> std::same_as<void>;

            { renderer.beginFrame(color) } noexcept -> std::same_as<bool>;
            { renderer.endFrame() } noexcept -> std::same_as<void>;
            { renderer.presentFrame() } noexcept -> std::same_as<void>;
        };

    using RendererVariant = std::variant<OpenGL>;
}