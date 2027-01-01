module;
export module render.vulkan.common:instance;
import core.frontend;
import vulkan;
import std;
import :vulkan_wrapper;
export namespace render::vulkan {
[[nodiscard]] auto createInstance(
    std::uint32_t required_version,
    core::frontend::WindowSystemType wst = core::frontend::WindowSystemType::Headless,
    bool enable_validation = false) -> Instance;
}
