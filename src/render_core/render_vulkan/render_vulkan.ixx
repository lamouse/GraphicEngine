export module render.vulkan.impl;

import render;
import core.frontend;
import render.vulkan.common;
import render.vulkan;
import std;
export namespace render::vulkan {

class RendererVulkan final : public RenderBase {
    public:
        RendererVulkan(const RendererVulkan&) = delete;
        RendererVulkan(RendererVulkan&&) noexcept = delete;
        auto operator=(const RendererVulkan&) -> RendererVulkan& = delete;
        auto operator=(RendererVulkan&&) noexcept -> RendererVulkan& = delete;

        explicit RendererVulkan(core::frontend::BaseWindow* window);
        void composite(std::span<FramebufferConfig> frame_buffers,
                       const ImGuiFun& func = nullptr) override;
        auto getGraphics() -> Graphic* override { return &m_vulkan_graphics; }
        ~RendererVulkan() override;

    private:
        Instance m_instance;
        DebugUtilsMessenger m_debug_messenger;
        SurfaceKHR m_surface;
        Device m_device;
        MemoryAllocator m_memory_allocator;
        StateTracker m_state_tracker;
        VulkanGraphics m_vulkan_graphics;
};
}  // namespace render::vulkan
