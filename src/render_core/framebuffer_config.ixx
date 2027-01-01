export module render:framebuffer_config;
import common.types;
import common;
import std;
export namespace render {
enum class BlendMode : u8 {
    Opaque,
    Premultiplied,
    Coverage,
};
struct FramebufferConfig {
        common::Rectangle<int> crop_rect;
        BlendMode blending{};
        u32 offset{};
        u32 width{};
        u32 height{};
        u32 stride{};
};
auto NormalizeCrop(const FramebufferConfig& framebuffer, u32 texture_width, u32 texture_height)
    -> common::Rectangle<f32>;
}  // namespace render
