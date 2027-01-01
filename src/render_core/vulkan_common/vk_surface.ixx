export module render.vulkan.common:surface;
import vulkan;
import core.frontend;
import :vulkan_wrapper;
export namespace render::vulkan {
auto createSurface(vk::Instance instance, const core::frontend::BaseWindow::WindowSystemInfo& wsi)
    -> SurfaceKHR;
}
