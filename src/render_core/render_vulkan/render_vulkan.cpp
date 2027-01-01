module;
#include "common/log.hpp"
module render.vulkan.impl;
import vulkan;
import render.vulkan.common;
constexpr auto LOG_MODULE = common::logger::Module::RenderVulkan;

namespace render::vulkan {
RendererVulkan::RendererVulkan(core::frontend::BaseWindow* window) try
    : RenderBase(window),
      instance(createInstance(vk::ApiVersion13, window->getWindowSystemInfo().type, true)) {
} catch (const std::exception& e) {
    LOG_ERROR(LOG_MODULE, "RendererVulkan constructor failed: {}", e.what());
    throw;
}
RendererVulkan::~RendererVulkan() {
    // void(device.getLogical().waitIdle());
}
void RendererVulkan::composite(std::span<FramebufferConfig> frame_buffers, const ImGuiFun& func) {}
}  // namespace render::vulkan
