export module render.vulkan:command_pool;
import render.vulkan.common;
import :resource_pool;
import :sync_semaphore;
import std;

export namespace render::vulkan {
class CommandPool final : public ResourcePool {
    public:
        explicit CommandPool(MasterSemaphore& master_semaphore_, const Device& device_);
        ~CommandPool() override;
        CommandPool(const CommandPool&) = delete;
        CommandPool(CommandPool&&) noexcept = delete;
        auto operator=(const CommandPool&) -> CommandPool& = delete;
        auto operator=(CommandPool&&) noexcept -> CommandPool& = delete;

        void allocate(std::size_t begin, std::size_t end) override;

        auto commit() -> vk::CommandBuffer;

    private:
        struct Pool;

        const Device& m_device;
        std::vector<Pool> m_pools;
};
}  // namespace render::vulkan