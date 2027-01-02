module;
module render.vulkan;
import :command_pool;
namespace {
constexpr std::size_t COMMAND_BUFFER_POOL_SIZE = 4;
}
namespace render::vulkan {
struct CommandPool::Pool {
        VulkanCommandPool handle;
        CommandBuffers cmdbufs;
};
CommandPool::CommandPool(MasterSemaphore& master_semaphore_, const Device& device)
    : ResourcePool(master_semaphore_, COMMAND_BUFFER_POOL_SIZE), m_device{device} {}

void CommandPool::allocate(std::size_t begin, std::size_t end) {
    // Command buffers are going to be committed, recorded, executed every single usage cycle.
    // They are also going to be reset when committed.
    Pool& pool = m_pools.emplace_back();
    ::vk::CommandPoolCreateInfo createInfo;
    createInfo.setQueueFamilyIndex(m_device.getGraphicsFamily())
        .setFlags(::vk::CommandPoolCreateFlagBits::eResetCommandBuffer |
                  ::vk::CommandPoolCreateFlagBits::eTransient);
    pool.handle = m_device.logical().createCommandPool(createInfo);
    pool.cmdbufs = pool.handle.Allocate(COMMAND_BUFFER_POOL_SIZE);
}

CommandPool::~CommandPool() = default;

auto CommandPool::commit() -> vk::CommandBuffer {
    const std::size_t index = commitResource();
    const auto pool_index = index / COMMAND_BUFFER_POOL_SIZE;
    const auto sub_index = index % COMMAND_BUFFER_POOL_SIZE;
    return m_pools[pool_index].cmdbufs[sub_index];
}

}  // namespace render::vulkan