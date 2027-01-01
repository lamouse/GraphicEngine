export module render.vulkan:graphics;
import render;
export namespace render::vulkan {
class VulkanGraphics : public Graphic {
    public:
        ~VulkanGraphics() override = default;
};
}  // namespace render::vulkan
