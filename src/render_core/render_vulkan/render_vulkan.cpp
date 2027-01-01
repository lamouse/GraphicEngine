module;
#include "common/log.hpp"
module render.vulkan.impl;
constexpr auto LOG_MODULE = common::logger::Module::RenderVulkan    ;

namespace render::vulkan {
    RendererVulkan::RendererVulkan(core::frontend::BaseWindow* window) try
    : RenderBase(window){
    } catch (const std::exception& e) {
        LOG_ERROR(LOG_MODULE, "RendererVulkan constructor failed: {}", e.what());
        throw;
    }
RendererVulkan::~RendererVulkan() {
    //void(device.getLogical().waitIdle());
}
void RendererVulkan::composite(std::span<FramebufferConfig> frame_buffers,
                               const ImGuiFun& func) {}
}
