module;

module render;
import :core;
import render.vulkan.impl;
namespace render {
auto createRender(core::frontend::BaseWindow* window) -> std::unique_ptr<RenderBase> {
    return std::make_unique<render::vulkan::RendererVulkan>(window);
}
}  // namespace render
