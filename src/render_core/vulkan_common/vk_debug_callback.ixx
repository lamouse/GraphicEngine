export module render.vulkan.common:debug_callback;
export import :vulkan_wrapper;
export namespace render::vulkan {
[[nodiscard]] auto createDebugMessenger(::vk::Instance instance) -> DebugUtilsMessenger;
}
